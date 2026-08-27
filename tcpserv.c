#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/_endian.h>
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
  int listenfd, connfd;
  pid_t childpid;
  socklen_t chilen;
  struct sockaddr_in cliaddr, servaddr;
  listenfd = socket(AF_INET, SOCK_STREAM, 0);
  // bzero(&servaddr, sizeof(servaddr));
  memset(&servaddr, 0, sizeof(servaddr));
  servaddr.sin_family = AF_INET;
  servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
  servaddr.sin_port = htons(SERV_PORT);
  bind(listenfd, (const struct sockaddr *)&servaddr, sizeof(servaddr));
  listen(listenfd, LISTENQ);
  signal(SIGCHLD, sig_chld);
  for (;;) {
    chilen = sizeof(cliaddr);
    connfd = accept(listenfd, (struct sockaddr *)&cliaddr, &chilen);
    if (connfd < 0) {
      if (errno == EINTR) {
        continue;
      } else {
        perror("accept error");
        continue;
      }
    }
    if ((childpid = fork()) == 0) {
      close(listenfd);
      str_echo(connfd);
      exit(0);
    }
    close(connfd);
  }
}
