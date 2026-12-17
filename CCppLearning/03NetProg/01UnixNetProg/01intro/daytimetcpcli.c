#include	"unp.h"

int
main(int argc, char **argv)
{
	int					sockfd, n;
	char				recvline[MAXLINE + 1];
	struct sockaddr_in	servaddr;

	if (argc != 2)
		err_quit("usage: a.out <IPaddress>");

	// Create TPC socket
	if ( (sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) // 变量赋值和判断组合在一行（一种代码风格）
		err_sys("socket error");

	// Specify server's IP address and port
	bzero(&servaddr, sizeof(servaddr)); // 不使用 memset 而使用 bzero，形参上有区别，至于有什么效果有待深究
	servaddr.sin_family = AF_INET;
	servaddr.sin_port   = htons(13);	/* daytime server */
	if (inet_pton(AF_INET, argv[1], &servaddr.sin_addr) <= 0) // htons(), inet_pton() 都用于IP/Port格式转换
		err_quit("inet_pton error for %s", argv[1]);

	// Establish connection with server
	if (connect(sockfd, (SA *) &servaddr, sizeof(servaddr)) < 0)
		err_sys("connect error");

	// Read and display server's reply
	while ( (n = read(sockfd, recvline, MAXLINE)) > 0) { // 循环从 socket 读取 server 的响应消息
		recvline[n] = 0;	/* null terminate */
		if (fputs(recvline, stdout) == EOF) // 输出到 standard I/O
			err_sys("fputs error");
	}
	if (n < 0)
		err_sys("read error");

	exit(0);
}
