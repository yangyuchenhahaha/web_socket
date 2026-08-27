#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/_types/_ssize_t.h>
#include <sys/socket.h>
#include <unistd.h>

#define SERV_PORT 9877
#define MAXLINE 4096

struct args {
  long arg1;
  long arg2;
};

struct result {
  long sum;
};

void str_cli(FILE *fp, int sockfd) {
  char sendline[MAXLINE], recvline[MAXLINE];
  struct args args;
  struct result result;
  ssize_t n;

  while (fgets(sendline, MAXLINE, fp) != NULL) {
    if (sscanf(sendline, "%ld%ld", &args.arg1, &args.arg2) != 2) {
      printf("invallid input:%s", sendline);
      continue;
    }
    write(sockfd, &args, sizeof(args));

    // sleep(1);
    // write(sockfd, sendline + 1, strlen(sendline) - 1);

    n = read(sockfd, &result, sizeof(result));
    if (n == 0) {
      perror("str_cli: server terminated prematurely");
    }

    // fwrite(recvline, 1, (size_t)n, stdout);
    printf("%ld\n", result.sum);
  }
}

int main(int argc, char *argv[]) {
  int i, sockfd;
  struct sockaddr_in servaddr;

  if (argc != 2) {
    perror("usage: tcpcli <IPaddress>");
  }

  sockfd = socket(AF_INET, SOCK_STREAM, 0);

  // bzero(&servaddr, sizeof(servaddr));
  memset(&servaddr, 0, sizeof(servaddr));
  servaddr.sin_family = AF_INET;
  servaddr.sin_port = htons(SERV_PORT);
  inet_pton(AF_INET, argv[1], &servaddr.sin_addr);
  connect(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr));
  str_cli(stdin, sockfd);
  exit(0);
}
