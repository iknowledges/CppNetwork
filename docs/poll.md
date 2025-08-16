# poll

跟select类似, 监控多路IO, 但poll不能跨平台。

```
#include <poll.h>
int poll(struct pollfd *fds, nfds_t nfds, int timeout);

struct pollfd {
    int fd; /* 文件描述符 */
    short events; /* 监控的事件 */
    short revents; /* 监控事件中满足条件返回的事件 */
};

POLLIN	    数据可读
POLLOUT		数据可写
POLLERR     发生错误
```

- fds: 传入传出参数, 实际上是一个pollfd结构体数组
  - fds.fd: 要监控的文件描述符
  - fds.events: POLLIN可读事件，POLLOUT可写事件，POLLERR异常事件
  - fds.revents: 返回的事件
- nfds：告诉内核监控数组中有多少文件描述符需要被监控，具体是：数组下标的最大值+1
- timeout：毫秒级等待。（1）-1：一直阻塞，直到有事件发生；（2）0：立即返回，不阻塞进程；（3）>0：等待指定毫秒数，如当前系统时间精度不够毫秒，向上取值。
- 返回值: >0表示发生变化的文件描述符的个数；=0表示没有文件描述符发生变化；-1表示异常。

如果不再监控某个文件描述符时，可以把pollfd中，fd设置为-1，poll不再监控此pollfd，下次返回时，把revents设置为0。

说明: 

1. 当poll函数返回的时候, 结构体当中的fd和events没有发生变化, 究竟有没有事件发生由revents来判断, 所以poll是请求和返回分离.
2. struct pollfd结构体中的fd成员若赋值为-1, 则poll不会监控.
3. 相对于select, poll没有本质上的改变; 但是poll可以突破1024的限制。

在/proc/sys/fs/file-max查看一个进程可以打开的socket描述符上限.

如果需要可以修改配置文件: /etc/security/limits.conf，加入如下配置信息, 然后重启终端即可生效：

```
* soft nofile 1024
* hard nofile 100000
```

soft和hard分别表示ulimit命令可以修改的最小限制和最大限制

poll服务端：[poll.c](../codes/poll/poll.c)