#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <sys/prctl.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <stdbool.h>
#include <fcntl.h>
#include <err.h>
#include <errno.h>
#include <unistd.h>
#include <stdarg.h>
#include <time.h>
#include <string.h>
#include <sys/timerfd.h>
#include <poll.h>
#include <bsd/libutil.h>

#define PID_FILE "/run/user/1000/pomoschni.pid"
#define SOCK_FILE "/run/user/1000/pomoschni.sock"
#define LOG_FILE "/home/schnei/.local/state/pomoschni.log"
#define QUICKSHELL_FILE "/home/schnei/Projects/pomoschni/breakscreen.qml"
#define WORK_LEN 20
#define BREAK_LEN 20

static FILE *log_file = NULL;

struct pomoschni {
    bool working;
    bool paused;
    bool start_work_automatically;
    pid_t breakscreen_pid;
    struct itimerspec time_left;
    struct pollfd fds[2];
    int sock;
    int timer_fd;
};

void log_msg(const char *fmt, ...) {
    if (!log_file) return;

    int e = errno;
    time_t t = time(NULL);
    struct tm tm;
    localtime_r(&t, &tm);
    char ts[20];
    strftime(ts, sizeof ts, "%H:%M:%S", &tm);

    fprintf(log_file, "%s ", ts);
    va_list ap;
    va_start(ap, fmt);
    vfprintf(log_file, fmt, ap);
    va_end(ap);
    fputc('\n', log_file);
    fprintf(log_file, ": %s (errno=%d)\n", strerror(e), e);
    fflush(log_file);
}

int init_socket(struct pomoschni *pomo){
    struct sockaddr_un sock_addr= {
        .sun_family = AF_UNIX,
        .sun_path = SOCK_FILE,
    };

    pomo->sock = socket(AF_UNIX, SOCK_STREAM, 0);

    if(pomo->sock < 0){
        log_msg("Could not create socket");
        return -1;
    }

    unlink(SOCK_FILE);
    if(bind(pomo->sock, (struct sockaddr *)&sock_addr, sizeof(sock_addr)) < 0){
        log_msg("Could not bind the socket");
        return -1;
    }

    if(listen(pomo->sock, 0) < 0){
        log_msg("Listen failed!");
        return -1;
    }

    return 0;
}

void format_time(const struct itimerspec *rem, char out[6])
{
    time_t s = rem->it_value.tv_sec;
    if (s < 0) s = 0;

    unsigned min = (int)(s / 60);
    unsigned sec = (int)(s % 60);
    if (min > 99) { min = 99; sec = 59; } // clamp to "99:59"
    snprintf(out, 6, "%02d:%02d", min, sec);
}

void write_status(struct pomoschni *pomo, int client_fd){
    struct itimerspec time_remaining = {0};
    char time_formatted[6];

    if(pomo->paused)
        time_remaining = pomo->time_left;
    else
        timerfd_gettime(pomo->timer_fd, &time_remaining);

    format_time(&time_remaining, time_formatted);
    char msg[100] = {0};
    int msg_len = snprintf(
            msg, sizeof msg,
            "{\"text\": \"%s\", \"tooltip\": \"%s\", \"seconds\": %ld}",
            time_formatted,
            pomo->working ? "WORK" : "BREAK",
            time_remaining.it_value.tv_sec
            );

    if(write(client_fd, msg, msg_len) < 0){
        log_msg("Could not write status to !");
    };
}

void handle_toggle(struct pomoschni *pomo){
    struct itimerspec disarm = {0};

    pomo->paused = !pomo->paused;

    if(pomo->paused){
        timerfd_settime(pomo->timer_fd, 0, &disarm, &pomo->time_left);
    }else{
        timerfd_settime(pomo->timer_fd, 0, &pomo->time_left, NULL);
    }
}

void reset_pomo(struct pomoschni *pomo){
    struct itimerspec disarm = {0};
    pomo->working = true;
    pomo->paused = true;
    pomo->time_left.it_interval.tv_sec = 0;
    pomo->time_left.it_interval.tv_nsec = 0;
    pomo->time_left.it_value.tv_sec = WORK_LEN;
    pomo->time_left.it_value.tv_nsec = 0;
    timerfd_settime(pomo->timer_fd, 0, &disarm, NULL);
}

void handle_request(struct pomoschni *pomo){
    char msg[6] = {0};
    ssize_t rc;
    int client_fd = accept(pomo->sock, NULL, NULL);

    rc = read(client_fd, &msg, sizeof(msg));
    if(rc < 0){
        log_msg("Read from client error!");
        close(client_fd);
        exit(EXIT_FAILURE);
        return;
    }

    if(strcmp("status", msg) == 0){
        write_status(pomo, client_fd);
    }else if (strcmp("toggle", msg) == 0){
        handle_toggle(pomo);
    }else if(strcmp("reset", msg) == 0){
        reset_pomo(pomo);
    }else{
        log_msg("Invalid message");
    }
    close(client_fd);
}

void start_breakscreen(struct pomoschni *pomo){
    pomo->breakscreen_pid = fork();
    if(pomo->breakscreen_pid < 0){
        log_msg("Could not fork");
    }else if(pomo->breakscreen_pid == 0){
        prctl(PR_SET_PDEATHSIG, SIGTERM); // Kill quickshell if server dies?
        if(execlp("quickshell", "quickshell", "--path", QUICKSHELL_FILE, (char *)NULL) < 0){
            log_msg("Could not execute quickshell");
        }
    }
}

void stop_breakscreen(struct pomoschni *pomo){
    if (pomo->breakscreen_pid < 0){
        log_msg("No breakscreen");
    }
    kill(pomo->breakscreen_pid, SIGTERM);
}

void toggle_state(struct pomoschni *pomo){
    uint64_t expir;
    read(pomo->timer_fd, &expir, sizeof(expir));

    pomo->working = !pomo->working;
    pomo->time_left.it_value.tv_sec = pomo->working ? WORK_LEN : BREAK_LEN;

    if (pomo->working && !pomo->start_work_automatically){
        pomo->paused = true;
        // stop_breakscreen(pomo);
    }
    else if (!pomo->working){
        timerfd_settime(pomo->timer_fd, 0, &pomo->time_left, NULL);
        start_breakscreen(pomo);
    }else {
        timerfd_settime(pomo->timer_fd, 0, &pomo->time_left, NULL);
    }

}

void pomodoro(struct pomoschni *pomo){
    pomo->timer_fd = timerfd_create(CLOCK_MONOTONIC, O_NONBLOCK);

    if(pomo->timer_fd < 0){
        perror("Could not create timer fd");
        exit(EXIT_FAILURE);
    }

    pomo->fds[0].fd = pomo->timer_fd;
    pomo->fds[0].events = POLLIN;

    pomo->fds[1].fd = pomo->sock;
    pomo->fds[1].events = POLLIN;

    log_msg("Server started at %d", getpid());
    while(true){
        poll(pomo->fds, 2, -1);
        if(pomo->fds[0].revents & POLLIN)
            toggle_state(pomo);
        else if(pomo->fds[1].revents & POLLIN)
            handle_request(pomo);
        else
            log_msg("Poll returned something weird!");
    }
}

bool not_valid_arg(char *arg){
    if (strcmp("status", arg) == 0 || strcmp("toggle", arg) == 0 || strcmp("reset", arg) == 0){
        return false;
    }
    return true;
}

void send_request(int argc, char *argv[]){
    char msg[100] = {0};
    struct sockaddr_un sock_addr= {
        .sun_family = AF_UNIX,
        .sun_path = SOCK_FILE,
    };

    if(argc < 2 || not_valid_arg(argv[1])){
        fprintf(stderr, "Usage: pomoschni [status|toggle|reset]\n");
        exit(EXIT_FAILURE);
    }

    int sock = socket(AF_UNIX, SOCK_STREAM, 0);
    int rc = connect(sock, &sock_addr, sizeof(sock_addr));
    if (rc < 0){
        fprintf(stderr, "Could not connect to pomodoro server!\n");
        exit(EXIT_FAILURE);
    }

    write(sock, argv[1], strlen(argv[1]));

    if(strcmp("status", argv[1]) == 0){
        read(sock, msg, 100);
        fprintf(stdout, "%s", msg);
    }
}

bool daemon_running(struct pidfh *pfh){
    pfh = pidfile_open(PID_FILE, 0600, NULL);
    if (pfh == NULL) {
        if (errno == EEXIST) {
            return true;
        }
        fprintf(stderr, "ERROR! Could not create pid_file.\n");
        exit(EXIT_FAILURE);
    }
    return false;
}

int main(int argc, char *argv[]){
    struct pidfh *pfh = NULL;

    struct pomoschni pomo = {
        .working = true,
        .start_work_automatically = false,
        .paused = true,
        .time_left = {
            .it_interval = {.tv_sec = 0, .tv_nsec = 0},
            .it_value = {.tv_sec = WORK_LEN, .tv_nsec = 0},
        },
    };

    log_file = fopen(LOG_FILE, "w");
    setvbuf(log_file, NULL, _IOLBF, 0);

    if(daemon_running(pfh)){
        send_request(argc, argv);
        return 0;
    }

    if (daemon(0, 0) == -1) {
        pidfile_remove(pfh);
        exit(EXIT_FAILURE);
    }

    pidfile_write(pfh);

    if(init_socket(&pomo) < 0){
        exit(EXIT_FAILURE);
    }

    pomodoro(&pomo);

    log_msg("Server quitting");
    pidfile_remove(pfh);
    exit(EXIT_SUCCESS);
}
