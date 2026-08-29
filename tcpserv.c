#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/_endian.h>
#include <sys/_select.h>
#include <sys/_types/_fd_def.h>
#include <sys/_types/_pid_t.h>
#include <sys/_types/_socklen_t.h>
#include <sys/_types/_ssize_t.h>
#include <sys/errno.h>
#include <sys/signal.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

#define SERV_PORT 9877
#define LISTENQ 1024
#define MAXLINE 4096

struct args {
  long arg1;
  long arg2;
};

struct result {
  long sum;
};

void str_echo(int sockfd) {
  struct args args;
  struct result result;
  ssize_t n;
  // char line[MAXLINE];
  for (;;) {
    if ((n = read(sockfd, &args, sizeof(args))) == 0) {
      return;
    }
    result.sum = args.arg1 + args.arg2;
    write(sockfd, &result, sizeof(result));
  }
}

void sig_chld(int signo) {
  pid_t pid;
  int stat;

  while ((pid = waitpid(-1, &stat, WNOHANG)) > 0) {
    printf("child %d terminated\n", pid);
  }
  return;
}

int main(int argc, char *argv[]) {
  int i, maxi, maxfd, listenfd, connfd, sockfd;
  int nready, client[FD_SETSIZE];
  ssize_t n;
  fd_set rset, allset;
  char buf[MAXLINE];
  socklen_t clilen;
  struct sockaddr_in cliaddr, servaddr;

  listenfd = socket(AF_INET, SOCK_STREAM, 0);
  // bzero(&servaddr, sizeof(servaddr));
  memset(&servaddr, 0, sizeof(servaddr));
  servaddr.sin_family = AF_INET;
  servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
  servaddr.sin_port = htons(SERV_PORT);
  bind(listenfd, (const struct sockaddr *)&servaddr, sizeof(servaddr));
  listen(listenfd, LISTENQ);

  maxfd = listenfd;
  maxi = -1;
  for (i = 0; i < FD_SETSIZE; i++) {
    client[i] = -1;
  }
  FD_ZERO(&allset);
  FD_SET(listenfd, &allset);
  for (;;) {
    rset = allset;
    nready = select(maxfd + 1, &rset, NULL, NULL, NULL);

    if (FD_ISSET(listenfd, &rset)) {
      clilen = sizeof(cliaddr);
      connfd = accept(listenfd, (struct sockaddr *)&cliaddr, &clilen);

      for (i = 0; i < FD_SETSIZE; i++) {
        if (client[i] < 0) {
          client[i] = connfd;
          break;
        }
      }
      if (i == FD_SETSIZE) {
        perror("too many clients");
      }
      FD_SET(connfd, &allset);
      if (connfd > maxfd) {
        maxfd = connfd;
      }
      if (i > maxi) {
        maxi = i;
      }
      if (--nready <= 0) {
        continue;
      }
    }

    for (i = 0; i <= maxi; i++) {
      if ((sockfd = client[i]) < 0) {
        continue;
      }
      if (FD_ISSET(sockfd, &rset)) {
        if ((n = read(sockfd, buf, MAXLINE)) == 0) {
          close(sockfd);
          FD_CLR(sockfd, &allset);
          client[i] = -1;
        } else {
          write(sockfd, buf, n);
        }
        if (--nready <= 0) {
          break;
        }
      }
    }
  }
}
