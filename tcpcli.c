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

void str_cli(FILE *fp, int sockfd) {
  char sendline[MAXLINE], recvline[MAXLINE];
  ssize_t n;

  while (fgets(sendline, MAXLINE, fp) != NULL) {
    write(sockfd, sendline, strlen(sendline));

    n = read(sockfd, recvline, sizeof(recvline));
    if (n <= 0) {
      if (n < 0) {
        perror("read");
      }
      return;
    }

    fwrite(recvline, 1, (size_t)n, stdout);
  }
}

int main(int argc, char *argv[]) {
  int i, sockfd[5];
  struct sockaddr_in servaddr;

  if (argc != 2) {
    perror("usage: tcpcli <IPaddress>");
  }

  for (i = 0; i < 5; i++) {
    sockfd[i] = socket(AF_INET, SOCK_STREAM, 0);

    bzero(&servaddr, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(SERV_PORT);
    inet_pton(AF_INET, argv[1], &servaddr.sin_addr);
    connect(sockfd[i], (const struct sockaddr *)&servaddr, sizeof(servaddr));
  }
  str_cli(stdin, sockfd[0]);
  exit(0);
}
