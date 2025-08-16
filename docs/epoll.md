# epoll

## epoll基础

将检测文件描述符的变化委托给内核去处理, 然后内核将发生变化的文件描述符对应的事件返回给应用程序.

函数介绍:

```
int epoll_create(int size);
```

- 函数说明: 创建一颗epoll树，返回一个树根节点
- 参数说明:
  - size: 最大节点数, 此参数在linux 2.6.8已被忽略, 但必须传递一个大于0的数。
- 返回值:
  - 成功: 返回一个大于0的文件描述符, 代表整个树的树根.
  - 失败: 返回-1, 并设置errno值.

```
int epoll_ctl(int epfd, int op, int fd, struct epoll_event *event);

typedef union epoll_data {
    void        *ptr;
    int          fd;
    uint32_t     u32;
    uint64_t     u64;
} epoll_data_t;

struct epoll_event {
    uint32_t     events;      /* Epoll events */
    epoll_data_t data;        /* User data variable */
};
```

- 函数说明: 将要监听的节点在epoll树上添加, 删除和修改
- 参数说明:
  - epfd: epoll树根节点
  - op: EPOLL_CTL_ADD: 添加事件节点到树；EPOLL_CTL_DEL: 从树上删除事件节点；EPOLL_CTL_MOD: 修改树上对应的事件节点
  - fd: 事件节点对应的文件描述符
  - event.events常用的有:EPOLLIN读事件；EPOLLOUT写事件；EPOLLERR错误事件
  - event.fd: 要监控的事件对应的文件描述符

```
int epoll_wait(int epfd, struct epoll_event *events, int maxevents, int timeout);
```

- 函数说明：等待内核返回事件发生
- 参数说明：
  - epfd: epoll树根节点
  - events: 传出参数, 其实是一个事件结构体数组
  - maxevents: events数组大小
  - timeout: -1表示永久阻塞；0: 立即返回；>0表示超时等待事件
- 返回值:
  - 成功: 返回发生事件的个数
  - 失败: 若timeout=0, 没有事件发生则返回; 返回-1, 设置errno值

epoll_wait的events是一个传出参数，调用epoll_ctl传递给内核什么值，当epoll_wait返回的时候，内核就传回什么值，不会对struct event的结构体变量的值做任何修改。

epoll服务端：[01-epoll.c](../codes/epoll/01-epoll.c)

## epoll进阶

### epoll的两种工作模式

- LT(Level Triggered): 水平触发，只要缓冲区有数据就会一直触发。
- ET(Edge Triggered): 边缘触发，缓冲区中有数据只会通知一次，之后再有数据才会通知(若是读数据的时候没有读完，则剩余的数据不会再通知，直到有新的数据到来)。

说明：

1. epoll默认情况下是LT模式，在这种模式下，若读数据一次性没有读完，缓冲区还有可读数据，则epoll_wait还会再次通知。
2. 若将epoll设置为ET模式，若读数据的时候一次性没有读完，则epoll_wait不再通知，直到下次有新的数据发来。

EPOLL模型测试：[02-epoll.c](../codes/epoll/02-epoll.c)

思考：

1. 在ET模式下，如何在epoll_wait返回一次的情况下读完数据？

答：循环读数据，直到读完数据，但是读完数据之后会阻塞。

2. ET模式下，一次性读完数据后还需要设置什么？

答：将通信文件描述符设置为非阻塞模式。

测试代码见：[03-epoll.c](../codes/epoll/03-epoll.c)

### epoll反应堆

epoll反应堆实际上是应用了C++的封装思想，一个事件的产生会触发一系列连锁反应，时间产生之后最终调用的是回调函数。

```
typedef union epoll_data {
    void        *ptr;
    int          fd;
    uint32_t     u32;
    uint64_t     u64;
} epoll_data_t;
```

epoll_wait返回的时候，返回有变化的事件节点，节点中保持的事件信息就是调用epoll_ctl函数上树的事件信息，由此可以获得ptr指向的结构体信息，也就能够获取对应的文件描述符、事件和回调函数，最终调用回调函数处理该事件，而回调函数是由用户自己编写的。

ptr实际指向的是一个结构体，这个结构体中至少包含文件描述符、事件和回调函数。

EPOLL反应堆简单版：[reactor_1.c](../codes/epoll/reactor_1.c)
EPOLL反应堆复杂版：[epoll_loop_2.c](../codes/epoll/epoll_loop_2.c)