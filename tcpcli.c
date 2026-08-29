#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/_select.h>
#include <sys/_types/_fd_def.h>
#include <sys/_types/_ssize_t.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

#define SERV_PORT 9877
#define MAXLINE 4096

int max(int left, int right) {
  if (left > right) {
    return left;
  }
  return right;
}

void str_cli(FILE *fp, int sockfd) {
  int maxfdp1, stdineof;
  fd_set rset;
  char buf[MAXLINE];
  int n;

  stdineof = 0;
  FD_ZERO(&rset);
  for (;;) {
    if (stdineof == 0) {
      FD_SET(fileno(fp), &rset);
    }
    FD_SET(sockfd, &rset);
    maxfdp1 = max(fileno(fp), sockfd) + 1;
    select(maxfdp1, &rset, NULL, NULL, NULL);

    // socket is readable
    if (FD_ISSET(sockfd, &rset)) {
      if ((n = read(sockfd, buf, MAXLINE)) == 0) {
        if (stdineof == 1) {
          return;
        } else {
          perror("str_cli:server terminated prematurely");
        }
      }
      write(fileno(stdout), buf, n);
    }

    // input is readable
    if (FD_ISSET(fileno(fp), &rset)) {
      if ((n = read(fileno(fp), buf, MAXLINE)) == 0) {
        stdineof = 1;
        shutdown(sockfd, SHUT_WR);
        FD_CLR(fileno(fp), &rset);
        continue;
      }
      write(sockfd, buf, n);
    }
  }
}

int main(int argc, char *argv[]) {
  int sockfd;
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
