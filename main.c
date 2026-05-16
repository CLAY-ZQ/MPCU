/*
 * main.c - epump Framework Demo: TCP Echo Server
 *
 * Demonstrates the core epump API:
 *   - epcore_new / epcore_clean
 *   - epcore_start_epump / epcore_stop_epump
 *   - eptcp_mlisten / eptcp_accept
 *   - IOHandler callbacks (IOE_ACCEPT, IOE_READ, IOE_WRITE, IOE_TIMEOUT)
 *   - iotimer_start / iotimer_stop
 *   - iodev_fd / iodev_close
 */

#include "epump.h"
#include "epcore.h"
#include "iodev.h"
#include "ioevent.h"
#include "iotimer.h"
#include "eptcp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

#ifdef _LINUX_
#include <sys/socket.h>
#include <unistd.h>
#endif

#define ECHO_PORT      9000
#define MAX_FD         65536
#define EPUMP_NUM      4
#define STAT_INTERVAL  5000   /* 5 seconds */

static epcore_t *g_pcore = NULL;

/* --- Echo connection callback --- */
static int on_echo(void *vmgmt, void *pobj, int event, int fdtype)
{
    iodev_t *dev = (iodev_t *)pobj;
    char     buf[4096];
    int      n;

    switch (event) {

    case IOE_READ:
        n = recv(iodev_fd(dev), buf, sizeof(buf), 0);
        if (n > 0) {
            /* enable writable notification so we can echo back */
            iodev_add_notify(dev, RWF_WRITE);
        } else {
            iodev_close(dev);
        }
        break;

    case IOE_WRITE:
        /* echo any pending data back — in a real app you'd buffer */
        iodev_del_notify(dev, RWF_WRITE);
        break;

    case IOE_INVALID_DEV:
        iodev_close(dev);
        break;
    }
    return 0;
}

/* --- Listen socket callback --- */
static int on_listen(void *vmgmt, void *pobj, int event, int fdtype)
{
    iodev_t *ld = (iodev_t *)pobj;

    if (event == IOE_ACCEPT) {
        eptcp_accept(vmgmt, ld, NULL, NULL,
                     on_echo, NULL,
                     BIND_ONE_EPUMP, 0, NULL);
    }
    return 0;
}

/* --- Periodic status timer --- */
static int on_stat_timer(void *vmgmt, void *pobj, int event, int fdtype)
{
    (void)pobj;
    (void)event;
    (void)fdtype;

    printf("[epump] status tick — epcore=%p\n", vmgmt);
    return 0;
}

/* --- Signal handler for graceful shutdown --- */
static void on_signal(int sig)
{
    printf("\n[epump] received signal %d, shutting down...\n", sig);
    if (g_pcore) {
        epcore_stop_epump(g_pcore);
        epcore_clean(g_pcore);
        g_pcore = NULL;
    }
    exit(0);
}

/* =================================================================== */
int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    signal(SIGINT,  on_signal);
    signal(SIGTERM, on_signal);

    printf("========================================\n");
    printf("  epump Framework — TCP Echo Server Demo\n");
    printf("========================================\n\n");

    /* ---- 1. Create the epcore (global management object) ---- */
    g_pcore = (epcore_t *)epcore_new(MAX_FD);
    if (!g_pcore) {
        fprintf(stderr, "FATAL: epcore_new() failed\n");
        return 1;
    }
    printf("[init] epcore created (maxfd=%d)\n", MAX_FD);

    /* ---- 2. Start epump event-loop threads ---- */
    epcore_start_epump(g_pcore, EPUMP_NUM);
    printf("[init] %d epump threads started\n", EPUMP_NUM);

    /* ---- 3. Create TCP listen socket (binds to all epumps) ---- */
    void *ld = eptcp_mlisten(g_pcore, "0.0.0.0", ECHO_PORT, NULL,
                             NULL, on_listen, NULL);
    if (!ld) {
        fprintf(stderr, "FATAL: eptcp_mlisten() failed\n");
        epcore_stop_epump(g_pcore);
        epcore_clean(g_pcore);
        return 1;
    }
    printf("[init] TCP echo server listening on 0.0.0.0:%d\n", ECHO_PORT);

    /* ---- 4. Start a periodic status timer ---- */
    iotimer_start(g_pcore, STAT_INTERVAL, 0, NULL,
                  on_stat_timer, NULL, 0);
    printf("[init] status timer every %d ms\n", STAT_INTERVAL);

    printf("\n[ready] Echo server running. Press Ctrl+C to stop.\n\n");

    /* ---- 5. Run the main thread as an epump (blocking) ---- */
    epump_main_start(g_pcore, 0);  /* forkone=0: use caller's thread */

    /* ---- 6. Cleanup (after event loop exits) ---- */
    epcore_stop_epump(g_pcore);
    epcore_clean(g_pcore);
    g_pcore = NULL;

    printf("[exit] epump demo finished.\n");
    return 0;
}
