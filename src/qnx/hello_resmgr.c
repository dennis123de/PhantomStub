/* Minimal QNX resource-manager smoke test for issue #5. */
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define IOFUNC_OCB_T struct hello_ocb
#include <sys/iofunc.h>
#include <sys/neutrino.h>
#include <sys/dispatch.h>
#include <sys/resmgr.h>
#include <stdint.h>

#define HELLO_PATH "/dev/phantom_hello"
#define HELLO_TEXT "Hello from PhantomStub resource manager\n"

struct hello_ocb {
    iofunc_ocb_t base;
    uint64_t read_count;
    uint32_t private_flags;
};

static resmgr_connect_funcs_t connect_funcs;
static resmgr_io_funcs_t io_funcs;
static iofunc_attr_t attr;
static iofunc_mount_t mount;
static iofunc_funcs_t mount_funcs;
static volatile sig_atomic_t shutdown_requested;

static IOFUNC_OCB_T *hello_ocb_calloc(resmgr_context_t *ctp,
                                      IOFUNC_ATTR_T *device_attr) {
    IOFUNC_OCB_T *ocb;
    (void)ctp;
    (void)device_attr;
    ocb = (IOFUNC_OCB_T *)calloc(1U, sizeof(*ocb));
    return ocb;
}

static void hello_ocb_free(IOFUNC_OCB_T *ocb) {
    free(ocb);
}

static void request_shutdown(int signal_number) {
    (void)signal_number;
    shutdown_requested = 1;
}

static int hello_read(resmgr_context_t *ctp, io_read_t *msg,
                      RESMGR_OCB_T *ocb) {
    size_t length = sizeof(HELLO_TEXT) - 1U;
    size_t requested;
    size_t remaining;
    size_t offset;
    IOFUNC_OCB_T *client_ocb = (IOFUNC_OCB_T *)ocb;
    int status;

    status = iofunc_read_verify(ctp, msg, ocb, NULL);
    if (status != EOK) {
        return status;
    }
    if ((msg->i.xtype & _IO_XTYPE_MASK) != _IO_XTYPE_NONE) {
        return ENOSYS;
    }
    if (ocb->offset < 0) {
        return EINVAL;
    }
    offset = (size_t)ocb->offset;
    requested = (size_t)_IO_READ_GET_NBYTES(msg);
    remaining = offset < length ? length - offset : 0U;
    if (remaining > requested) {
        remaining = requested;
    }
    if (remaining == 0U) {
        (void)MsgReply(ctp->rcvid, 0, NULL, 0);
        return _RESMGR_NOREPLY;
    }
    status = MsgReply(ctp->rcvid, (int)remaining, HELLO_TEXT + offset,
                      remaining);
    if (status == -1) {
        return errno;
    }
    ocb->attr->flags |= IOFUNC_ATTR_ATIME | IOFUNC_ATTR_DIRTY_TIME;
    ocb->offset += (off_t)remaining;
    client_ocb->read_count++;
    return _RESMGR_NOREPLY;
}

int main(void) {
    dispatch_t *dpp;
    resmgr_attr_t resmgr_attr;
    dispatch_context_t *ctp;
    struct sigaction action;
    int id;
    int exit_status = EXIT_SUCCESS;

    memset(&action, 0, sizeof(action));
    action.sa_handler = request_shutdown;
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGINT, &action, NULL) == -1 ||
        sigaction(SIGTERM, &action, NULL) == -1) {
        perror("sigaction");
        return EXIT_FAILURE;
    }

    dpp = dispatch_create();
    if (dpp == NULL) {
        perror("dispatch_create");
        return EXIT_FAILURE;
    }
    memset(&resmgr_attr, 0, sizeof(resmgr_attr));
    resmgr_attr.nparts_max = 1;
    resmgr_attr.msg_max_size = 2048;
    iofunc_func_init(_RESMGR_CONNECT_NFUNCS, &connect_funcs,
                     _RESMGR_IO_NFUNCS, &io_funcs);
    io_funcs.read = hello_read;
    iofunc_mount_init(&mount, sizeof(mount));
    mount_funcs.nfuncs = _IOFUNC_NFUNCS;
    mount_funcs.ocb_calloc = hello_ocb_calloc;
    mount_funcs.ocb_free = hello_ocb_free;
    mount.funcs = &mount_funcs;
    iofunc_attr_init(&attr, S_IFNAM | 0444, NULL, NULL);
    attr.mount = &mount;
    id = resmgr_attach(dpp, &resmgr_attr, HELLO_PATH, _FTYPE_ANY, 0,
                       &connect_funcs, &io_funcs, &attr);
    if (id == -1) {
        perror("resmgr_attach");
        dispatch_destroy(dpp);
        return EXIT_FAILURE;
    }
    ctp = dispatch_context_alloc(dpp);
    if (ctp == NULL) {
        perror("dispatch_context_alloc");
        resmgr_detach(dpp, id, _RESMGR_DETACH_ALL);
        dispatch_destroy(dpp);
        return EXIT_FAILURE;
    }
    while (!shutdown_requested) {
        dispatch_context_t *next = dispatch_block(ctp);
        if (next == NULL) {
            if (shutdown_requested && errno == EINTR) {
                break;
            }
            perror("dispatch_block");
            exit_status = EXIT_FAILURE;
            break;
        }
        ctp = next;
        if (dispatch_handler(ctp) == -1) {
            if (shutdown_requested && errno == EINTR) {
                break;
            }
            perror("dispatch_handler");
            exit_status = EXIT_FAILURE;
            break;
        }
    }
    dispatch_context_free(ctp);
    if (resmgr_detach(dpp, id, _RESMGR_DETACH_ALL) == -1) {
        perror("resmgr_detach");
        exit_status = EXIT_FAILURE;
    }
    dispatch_destroy(dpp);
    return exit_status;
}
