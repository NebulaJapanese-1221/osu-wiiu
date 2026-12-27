#include <signal.h>

int sigaction(int sig, const struct sigaction *act, struct sigaction *oldact) {
    (void)sig;
    (void)act;
    (void)oldact;
    return 0;
}
