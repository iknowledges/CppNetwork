//IO多路复用-select
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <ctype.h>
#include "wrap.h"

// gcc -o select 01-select.c wrap.c
// 多次 nc 127.1 8888
// netstat -anp | grep 8888
int main()
{
	//创建socket
	int lfd = Socket(AF_INET, SOCK_STREAM, 0);

	//允许端口复用
	int opt = 1;
	setsockopt(lfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(int));

	//绑定bind
	struct sockaddr_in serv;
	serv.sin_family = AF_INET;
	serv.sin_port = htons(8888);
	serv.sin_addr.s_addr = htonl(INADDR_ANY);
	Bind(lfd, (struct sockaddr *)&serv, sizeof(serv));

	//监听listen
	Listen(lfd, 128);

	//定义fd_set类型的变量
	fd_set readfds;
	fd_set tmpfds;

	//清空readfds和tmpfds集合
	FD_ZERO(&readfds);
	FD_ZERO(&tmpfds);
	
	//将lfd加入到监控的读集合中，委托内核监控
	FD_SET(lfd, &readfds);

	int maxfd = lfd;
	int nready;
	int cfd;
	int i;
	int sockfd;
	int n;
	char buf[1024];

	while(1)
	{
		tmpfds = readfds;
		nready = select(maxfd+1, &tmpfds, NULL, NULL, NULL);
		if(nready<0)
		{
			if(errno==EINTR) //被信号打断
			{
				continue;
			}
			break;
		}
		printf("nready==[%d]\n", nready);

		// 有客户端连接请求到来
		if(FD_ISSET(lfd, &tmpfds))	
		{
			// 接收新的客户端连接请求
			cfd = Accept(lfd, NULL, NULL);

			// 将cfd加入到readfds集合中
			FD_SET(cfd, &readfds);

			// 修改内核的监控范围
			if(maxfd<cfd)
			{
				maxfd = cfd;
			}

			if(--nready==0)
			{
				continue;
			}

		}

		// 有数据发来的情况
		for(i=lfd+1;i<=maxfd;i++)
		{
			sockfd = i;
			// 判断sockfd文件描述符是否有变化
			if(FD_ISSET(sockfd, &tmpfds))
			{
				// 读数据
				memset(buf, 0x00, sizeof(buf));
				n = Read(sockfd, buf, sizeof(buf));
				if(n<=0)
				{
					//关闭连接
					close(sockfd);
					// 将sockfd从readfds中删除
					FD_CLR(sockfd, &readfds);
				}
				else
				{
					printf("n==[%d], buf==[%s]\n", n, buf);
					int k = 0;
					for(k=0;k<n;k++)
					{
						buf[k] = toupper(buf[k]);
					}
					Write(sockfd, buf, n);
				}

				if(--nready==0)
				{
					break;
				}
			}
		}
	}

	//关闭监听文件描述符
	close(lfd);

	return 0;
}
