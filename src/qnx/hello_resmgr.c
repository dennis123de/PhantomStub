/* Minimal QNX resource-manager smoke test for issue #5. */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/neutrino.h>
#include <sys/dispatch.h>
#include <sys/iofunc.h>
#include <sys/resmgr.h>
#include <stdint.h>

#define HELLO_PATH "/dev/phantom_hello"
#define HELLO_TEXT "Hello from PhantomStub resource manager\n"

static resmgr_connect_funcs_t connect_funcs;
static resmgr_io_funcs_t io_funcs;
static iofunc_attr_t attr;

static int hello_read(resmgr_context_t *ctp, io_read_t *msg,
                      RESMGR_OCB_T *ocb) {
    size_t length = sizeof(HELLO_TEXT) - 1U;
    size_t requested;
    size_t remaining;
    size_t offset;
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
    return _RESMGR_NOREPLY;
}

int main(void) {
    dispatch_t *dpp;
    resmgr_attr_t resmgr_attr;
    iofunc_mount_t mount;
    dispatch_context_t *ctp;
    int id;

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
    iofunc_attr_init(&attr, S_IFNAM | 0444, NULL, NULL);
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
    while (dispatch_block(ctp) != NULL) {
        if (dispatch_handler(ctp) == -1) {
            perror("dispatch_handler");
            dispatch_context_free(ctp);
            resmgr_detach(dpp, id, _RESMGR_DETACH_ALL);
            dispatch_destroy(dpp);
            return EXIT_FAILURE;
        }
    }
    dispatch_context_free(ctp);
    resmgr_detach(dpp, id, _RESMGR_DETACH_ALL);
    dispatch_destroy(dpp);
    return EXIT_SUCCESS;
}
