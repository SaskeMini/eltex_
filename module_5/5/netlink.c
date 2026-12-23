#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/slab.h>
#include <net/sock.h>
#include <linux/netlink.h>
#include <linux/skbuff.h>
#include <net/net_namespace.h>

#define NETLINK_USER 31
#define MAX_PAYLOAD 1024

static struct sock *nl_sk = NULL;

static void nl_recv_msg(struct sk_buff *skb)
{
    struct nlmsghdr *nlh;
    struct sk_buff *skb_out;
    u32 pid;
    int msg_size, res, payload_len;
    const char *reply_msg = "Default message 2";
    char *recv_buf;

    if (!skb) { return; }
    if (skb->len < nlmsg_total_size(0)) {
        pr_err("nl_module: received packet too short\n");
        return;
    }

    nlh = nlmsg_hdr(skb);
    if (nlh->nlmsg_len < NLMSG_HDRLEN || skb->len < nlh->nlmsg_len) {
        pr_err("nl_module: invalid nlmsg_len\n");
        return;
    }

    pid = nlh->nlmsg_pid;
    if (pid == 0) {
        pr_err("nl_module: invalid sender PID 0\n");
        return;
    }
    payload_len = nlmsg_len(nlh);
    if (payload_len >= MAX_PAYLOAD) { payload_len = MAX_PAYLOAD - 1; }


    recv_buf = kmalloc(payload_len + 1, GFP_KERNEL);
    if (!recv_buf) {
        pr_err("nl_module: failed to allocate memory for recv_buf\n");
        return;
    }

    memcpy(recv_buf, nlmsg_data(nlh), payload_len);
    recv_buf[payload_len] = '\0';

    pr_info("nl_module: received from PID %u: %s\n", pid, recv_buf);

    kfree(recv_buf);

    msg_size = strlen(reply_msg) + 1;
    skb_out = nlmsg_new(msg_size, GFP_KERNEL);
    if (!skb_out) {
        pr_err("nl_module: failed to allocate new skb\n");
        return;
    }

    nlh = nlmsg_put(skb_out, 0, 0, NLMSG_DONE, msg_size, 0);
    if (!nlh) {
        pr_err("nl_module: nlmsg_put failed\n");
        nlmsg_free(skb_out);
        return;
    }

    NETLINK_CB(skb_out).dst_group = 0;
    memcpy(nlmsg_data(nlh), reply_msg, msg_size);
    res = nlmsg_unicast(nl_sk, skb_out, pid);
    if (res < 0) { pr_err("nl_module: error while sending\n"); }
}

static int __init nl_module_init(void)
{
    struct netlink_kernel_cfg cfg = { .input = nl_recv_msg, };
    nl_sk = netlink_kernel_create(&init_net, NETLINK_USER, &cfg);
    if (!nl_sk) {
        pr_err("nl_module: error creating netlink socket\n");
        return -ENOMEM;
    }
    return 0;
}

static void __exit nl_module_exit(void) { if (nl_sk) { netlink_kernel_release(nl_sk); } }

module_init(nl_module_init);
module_exit(nl_module_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("KorotkovSasha");
MODULE_DESCRIPTION("eltex module 5 task 5");
