# libevent

## libevent的安装

从官网http://libevent.org上下载安装文件之后, 将安装文件上传到linux系统上;源码包的安装,以2.0.22版本为例,在官网可以下载到源码包libevent-2.0.22-stable.tar.gz, 安装步骤与第三方库源码包安装方式基本一致。

第一步：解压libevent-2.0.22-stable.tar.gz
1. 解压: tar -zxvf libevent-2.0.22-stable.tar.gz
2. cd到libevent-2.0.22-stable目录下, 查看README文件, 该文件里描述了安装的详细步骤, 可参照这个文件进行安装。

第二步：进入源码目录:
1. 执行配置./configure, 检测安装环境, 生成makefile。
   - 执行./configure的时候也可以指定路径, ./configure --prefix=/usr/xxxxx, 这样就可以安装到指定的目录下, 但是这样在进行源代码编译的时候需要指定用-I头文件的路径和用-L库文件的路径. 若默认安装不指定--prefix, 则会安装到系统默认的路径下, 编译的时候可以不指定头文件和库文件所在的路径。
2. 执行make命令编译整个项目文件。
   - 通过执行make命令, 会生成一些库文件(动态库和静态库)和可执行文件。
3. 执行sudo make install进行安装。
   - 安装需要root用户权限, 这一步需要输入当前用户的密码。
   - 执行这一步, 可以将刚刚编译成的库文件和可执行文件以及一些头文件拷贝到/usr/local目录下：（1）头文件拷贝到了/usr/local/include目录下；（2）库文件拷贝到了/usr/local/lib目录下。

进入到libevent-2.0.22-stable/sample下, 可以查看一些示例源代码文件。

安装文件的libevent库文件所在路径:libevent-2.0.22-stable/.libs。

使用libevent库编写代码在编译程序的时候需要指定库名:-levent。

由于安装的时候已经将头文件和库文件拷贝到了系统头文件所在路径/usr/local/include和系统库文件所在路径/usr/local/lib, 所以这里编译的时候可以不用指定-I和-L

## libevent的使用

### libevent的地基-event_base

使用libevent 函数之前需要分配一个或者多个 event_base 结构体, 每个event_base结构体持有一个事件集合, 可以检测以确定哪个事件是激活的, event_base结构相当于epoll红黑树的树根节点, 每个event_base都有一种用于检测某种事件已经就绪的“方法”(回调函数)。

通常情况下可以通过event_base_new函数获得event_base结构。下面介绍一些常用函数：

```
struct event_base *event_base_new(void);    //event.h的L:337
```

- 函数说明: 获得event_base结构。
- 参数说明: 无
- 返回值: 成功返回event_base结构体指针；失败返回NULL。

```
void event_base_free(struct event_base *);   //event.h的L:561
```

- 函数说明: 释放event_base指针

```
int event_reinit(struct event_base *base);  //event.h的L:349
```

- 函数说明: 如果有子进程, 且子进程也要使用base, 则子进程需要对event_base重新初始化, 此时需要调用event_reinit函数。
- 函数参数: 由event_base_new返回的执行event_base结构的指针。
- 返回值: 成功返回0, 失败返回-1

对于不同系统而言, event_base就是调用不同的多路IO接口去判断事件是否已经被激活, 对于linux系统而言, 核心调用的就是epoll, 同时支持poll和select。

```
const char **event_get_supported_methods(void);
```

- 函数说明: 获得当前系统(或者称为平台)支持的方法有哪些
- 参数: 无
- 返回值: 返回二维数组, 类似与main函数的第二个参数**argv

```
const char * event_base_get_method(const struct event_base *base);
```

- 函数说明: 获得当前base节点使用的多路io方法
- 函数参数: event_base结构的base指针
- 返回值: 获得当前base节点使用的多路io方法的指针

编写代码获得当前系统支持的多路IO方法和当前所使用的方法：[event.c](../codes/libevent/event.c)

### 等待事件产生-循环等待event_loop

libevent在地基打好之后, 需要等待事件的产生, 也就是等待事件被激活, 所以程序不能退出, 对于epoll来说, 我们需要自己控制循环, 而在libevent中也给我们提供了API接口, 类似where(1)的功能。

```
int event_base_loop(struct event_base *base, int flags);   //event.h的L:660
```

- 函数说明: 进入循环等待事件
- 参数说明:
  - base: 由event_base_new函数返回的指向event_base结构的指针
  - flags的取值：
    - `#define EVLOOP_ONCE 0x01`：只触发一次, 如果事件没有被触发, 阻塞等待
    - `#define EVLOOP_NONBLOCK 0x02`：非阻塞方式检测事件是否被触发, 不管事件触发与否, 都会立即返回。
- 注意：这个函数一般不用, 而大多数都调用libevent给我们提供的另外一个API。

```
int event_base_dispatch(struct event_base *base);   //event.h的L:364
```

- 函数说明：进入循环等待事件
- 参数说明：由event_base_new函数返回的指向event_base结构的指针
- 调用该函数, 相当于没有设置标志位的event_base_loop。程序将会一直运行, 直到没有需要检测的事件了, 或者被结束循环的API终止。

```
int event_base_loopexit(struct event_base *base, const struct timeval *tv);
int event_base_loopbreak(struct event_base *base);
struct timeval {
	long    tv_sec;                    
	long    tv_usec;            
};
```

两个函数的区别是如果正在执行激活事件的回调函数, 那么event_base_loopexit将在事件回调执行结束后终止循环（如果tv时间非NULL, 那么将等待tv设置的时间后立即结束循环）, 而event_base_loopbreak会立即终止循环。

### 事件驱动-event

事件驱动实际上是libevent的核心思想。主要的状态转化：

![01](image/libevent_01.png)

- 无效的指针(invalid ptr)：此时仅仅是定义了`struct event *ptr`。
- 非未决(non-pending)：相当于创建了事件, 但是事件还没有处于被监听状态, 类似于我们使用epoll的时候定义了`struct epoll_event ev`并且对ev的两个字段进行了赋值, 但是此时尚未调用epoll_ctl对事件上树。
- 未决(pending)：就是对事件开始监听, 暂时未有事件产生。相当于调用epoll_ctl对要监听的事件上树, 但是没有事件产生。
- 激活(active)：代表监听的事件已经产生, 这时需要处理, 相当于调用epoll_wait函数有返回, 当事件被激活以后, libevent会调用该事件对应的回调函数。

libevent的事件驱动对应的结构体为struct event, 对应的函数在图上也比较清晰, 下面介绍一下主要的函数:

```
typedef void (*event_callback_fn)(evutil_socket_t fd, short events, void *arg);
struct event *event_new(struct event_base *base, evutil_socket_t fd, short events, event_callback_fn cb, void *arg);
```

- 函数说明: event_new负责创建event结构指针, 同时指定对应的地基base, 		  还有对应的文件描述符, 事件, 以及回调函数和回调函数的参数。
- 参数说明：
  - base：对应的根节点--地基
  - fd：要监听的文件描述符
  - events：要监听的事件

```
#define  EV_TIMEOUT    0x01   //超时事件
#define  EV_READ       0x02    //读事件
#define  EV_WRITE      0x04    //写事件
#define  EV_SIGNAL     0x08    //信号事件
#define  EV_PERSIST     0x10    //周期性触发
#define  EV_ET         0x20    //边缘触发, 如果底层模型支持设置则有效, 若不支持则无效
```

若要想设置持续的读事件则：`EV_READ | EV_PERSIST`

cb回调函数, 原型如下：

```
typedef void (*event_callback_fn)(evutil_socket_t fd, short events, void *arg);
```

注意: 回调函数的参数就对应于event_new函数的fd, event和arg

```
#define evsignal_new(b, x, cb, arg) \
        event_new((b), (x), EV_SIGNAL|EV_PERSIST, (cb), (arg))

int event_add(struct event *ev, const struct timeval *timeout);
```

- 函数说明: 将非未决态事件转为未决态, 相当于调用epoll_ctl函数(EPOLL_CTL_ADD), 开始监听事件是否产生, 相当于epoll的上树操作.
- 参数说明：
  - ev: 调用event_new创建的事件
  - timeout: 限时等待事件的产生, 也可以设置为NULL, 没有限时。

```
int event_del(struct event *ev);
```

- 函数说明: 将事件从未决态变为非未决态, 相当于epoll的下树（epoll_ctl调用			EPOLL_CTL_DEL操作）操作。
- 参数说明: ev指的是由event_new创建的事件。

```
void event_free(struct event *ev);
```

- 函数说明: 释放由event_new申请的event节点。

编写一个基于event实现的tcp服务器：[event_server.c](../codes/libevent/01-event_server.c)

### 自带buffer的事件-bufferevent

bufferevent实际上也是一个event, 只不过比普通的event高级一些, 它的内部有两个缓冲区, 以及一个文件描述符（网络套接字）。一个网络套接字有读和写两个缓冲区, bufferevent同样也带有两个缓冲区, 还有就是libevent事件驱动的核心回调函数, 那么四个缓冲区以及触发回调的关系如下：

![02](image/libevent_02.png)

从图中可以得知, 一个bufferevent对应两个缓冲区, 三个回调函数, 分别是写回调, 读回调和事件回调：

- 读回调：当bufferevent将底层读缓冲区的数据读到自身的读缓冲区时触发读事件回调.
- 写回调：当bufferevent将自身写缓冲的数据写到底层写缓冲区的时候触发写事件回调, 由于数据最终是写入了内核的写缓冲区中, 应用程序已经无法控制, 这个事件对于应用程序来说基本没什么用, 只是通知功能.
- 事件回调：当bufferevent绑定的socket连接, 断开或者异常的时候触发事件回调.

主要使用的函数如下：

```
struct bufferevent *bufferevent_socket_new(struct event_base *base, evutil_socket_t fd, int options);
```

- 函数说明: bufferevent_socket_new 对已经存在socket创建bufferevent事件, 可用于后面讲到的连接监听器的回调函数中.
- 参数说明：
  - base：对应根节点
  - fd：文件描述符
  - options：bufferevent的选项：（1）BEV_OPT_CLOSE_ON_FREE：释放bufferevent自动关闭底层接口(当bufferevent被释放以后, 文件描述符也随之被close)；（2）BEV_OPT_THREADSAFE：使bufferevent能够在多线程下是安全的。

```
int bufferevent_socket_connect(struct bufferevent *bev, struct sockaddr *serv, int socklen);
```

- 函数说明: 该函数封装了底层的socket与connect接口, 通过调用此函数, 可以将bufferevent事件与通信的socket进行绑定, 
- 参数说明：
  - bev：需要提前初始化的bufferevent事件
  - serv：对端(一般指服务端)的ip地址, 端口, 协议的结构指针
  - socklen：描述serv的长度
- 说明: 调用此函数以后, 通信的socket与bufferevent缓冲区做了绑定, 后面调用了bufferevent_setcb函数以后, 会对bufferevent缓冲区的读写操作的事件设置回调函数, 当往缓冲区中写数据的时候会触发写回调函数, 当数据从socket的内核缓冲区读到bufferevent读缓冲区中的时候会触发读回调函数。

```
void bufferevent_free(struct bufferevent *bufev);
```

- 函数说明: 释放bufferevent

```
void bufferevent_setcb(struct bufferevent *bufev, bufferevent_data_cb readcb, bufferevent_data_cb writecb, bufferevent_event_cb eventcb, void *cbarg);
```

- 函数说明: bufferevent_setcb用于设置bufferevent的回调函数, readcb, writecb,eventcb分别对应了读回调, 写回调, 事件回调, cbarg代表回调函数的参数。

回调函数的原型：

```
typedef void (*bufferevent_data_cb)(struct bufferevent *bev, void *ctx);
typedef void (*bufferevent_event_cb)(struct bufferevent *bev, short what, void *ctx);
```

what代表对应的事件：
- BEV_EVENT_EOF--遇到文件结束指示
- BEV_EVENT_ERROR--发生错误
- BEV_EVENT_TIMEOUT--发生超时
- BEV_EVENT_CONNECTED--请求的过程中连接已经完成

```
int bufferevent_write(struct bufferevent *bufev, const void *data, size_t size);
```

- bufferevent_write是将data的数据写到bufferevent的写缓冲区

```
int bufferevent_write_buffer(struct bufferevent *bufev, struct evbuffer *buf);
```

- bufferevent_write_buffer是将数据写到写缓冲区另外一个写法, 实际上bufferevent的内部的两个缓冲区结构就是struct evbuffer。

```
size_t bufferevent_read(struct bufferevent *bufev, void *data, size_t size);
```

- bufferevent_read 是将bufferevent的读缓冲区数据读到data中, 同时将读到的数据从bufferevent的读缓冲清除。

```
int bufferevent_read_buffer(struct bufferevent *bufev, struct evbuffer *buf);
```

- bufferevent_read_buffer 将bufferevent读缓冲数据读到buf中, 接口的另外一种。

```
int bufferevent_enable(struct bufferevent *bufev, short event);

int bufferevent_disable(struct bufferevent *bufev, short event);
```

- bufferevent_enable与bufferevent_disable是设置事件是否生效, 如果设置为disable, 事件回调将不会被触发。

### 链接监听器-evconnlistener

链接监听器封装了底层的socket通信相关函数, 比如socket, bind, listen, accept这几个函数。链接监听器创建后实际上相当于调用了socket, bind, listen, 此时等待新的客户端连接到来, 如果有新的客户端连接, 那么内部先进行调用accept处理, 然后调用用户指定的回调函数。可以先看看函数原型, 了解一下它是怎么运作的：

函数声明所在的头文件：`event2/listener.h`

```
struct evconnlistener *evconnlistener_new_bind(struct event_base *base, 
    evconnlistener_cb cb, void *ptr, unsigned flags, int backlog, 
    const struct sockaddr *sa, int socklen);
```

函数说明: 是在当前没有套接字的情况下对链接监听器进行初始化, 看最后2个参数实际上就是bind使用的关键参数, backlog是listen函数的关键参数（略有不同的是, 如果backlog是-1, 那么监听器会自动选择一个合适的值, 如果填0, 那么监听器会认为listen函数已经被调用过了）, ptr是回调函数的参数, cb是有新连接之后的回调函数, 但是注意这个回调函数触发的时候, 链接器已经处理好新连接了, 并将与新连接通信的描述符交给回调函数。flags 需要参考几个值：

- LEV_OPT_LEAVE_SOCKETS_BLOCKING   文件描述符为阻塞的
- LEV_OPT_CLOSE_ON_FREE            关闭时自动释放
- LEV_OPT_REUSEABLE                端口复用
- LEV_OPT_THREADSAFE               分配锁, 线程安全

```
struct evconnlistener *evconnlistener_new(struct event_base *base,
    evconnlistener_cb cb, void *ptr, unsigned flags, int backlog,
    evutil_socket_t fd);
```

evconnlistener_new函数与前一个函数不同的地方在与后2个参数, 使用本函数时, 认为socket已经初始化好, 并且bind完成, 甚至也可以做完listen, 所以大多数时候, 我们都可以使用第一个函数。

两个函数的回调函数：

```
typedef void (*evconnlistener_cb)(struct evconnlistener *evl, evutil_socket_t fd, struct sockaddr *cliaddr, int socklen, void *ptr);
```

回调函数fd参数是与客户端通信的描述符, 并非是等待连接的监听的那个描述符, 所以cliaddr对应的也是新连接的对端地址信息, 已经是accept处理好的。

```
void evconnlistener_free(struct evconnlistener *lev);
```

函数说明: 释放链接监听器

```
int evconnlistener_enable(struct evconnlistener *lev);
```

函数说明: 使链接监听器生效

```
int evconnlistener_disable(struct evconnlistener *lev);
```

函数说明: 使链接监听器失效

如果上述函数都较为了解了, 可以尝试去看懂官方示例的代码：[hello-world.c](../codes/libevent/hello-world.c)

libevent客户端代码分析：[bufferevent_client.c](../codes/libevent/06_bufferevent_client.c)