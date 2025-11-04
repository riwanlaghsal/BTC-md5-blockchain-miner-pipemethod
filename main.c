//ldd: -lcrypto
#include <openssl/md5.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include <poll.h>

#define NUM_CHILDREN 10

int zeros(char *s, int n) {
  for (int i = 0; i < n; i++) {
    if (s[i] != '0') {
      return 0;
    }
  }
  return 1;
}

char hash[1 + 2*MD5_DIGEST_LENGTH] = {0};

char* md5hash (char *str) {
    unsigned char md5[MD5_DIGEST_LENGTH] = {0};
    MD5((unsigned char*)str, strlen(str), md5);
    for (int i = 0; i < MD5_DIGEST_LENGTH; i++) {
        sprintf(hash + 2*i, "%02x", md5[i]);
    }
    return hash;
}

void bruteforce(int first, int step, int zero, int pipe_write) {
  char str[20];
  int number = first;
  
  while (1) {
    sprintf(str, "%d", number);
    char *hash = md5hash(str);
    
    if (zeros(hash, zero)) {
      write(pipe_write, &number, sizeof(int));
      close(pipe_write);
      exit(0);
    }
    number += step;
  }
    
  }

int main (void) {
  int pipes[NUM_CHILDREN][2];
  
  for (int i = 0; i < NUM_CHILDREN; i++) {
      if (pipe(pipes[i]) == -1) {
          perror("Erreur lors de la création du pipe");
          exit(1);
      }
  }
  
  struct pollfd fds[NUM_CHILDREN];

  pid_t pids[NUM_CHILDREN];
  
  for (int i = 0; i < NUM_CHILDREN; i++) {
      pids[i] = fork();

      if (pids[i] == -1) {
          perror("Erreur lors du fork");
          exit(1);
      }

      if (pids[i] == 0) {
        close(pipes[i][0]);
		bruteforce(i, NUM_CHILDREN, 6, pipes[i][1]);
        close(pipes[i][1]);
        exit(0);     
      }
    
      close(pipes[i][1]);
      fds[i].fd = pipes[i][0];
      fds[i].events = POLLIN; 
  }
  
  int nonces[5];
  int count = 0;
  
  while (count < 5) {
      int nb_pipe = poll(fds, NUM_CHILDREN, -1);

      if (nb_pipe == -1) {
          perror("Erreur avec poll");
          exit(1);
      }

      for (int i = 0; i < NUM_CHILDREN; i++) {
          if (fds[i].revents & POLLIN) {
            int nonce;
            read(fds[i].fd, &nonce, sizeof(int));
            printf("Nonce trouvé par processus %d : %d\n", pids[i], nonce);

            nonces[count] = nonce;
            count++;
            
            close(fds[i].fd);

              if (count == 5) {
                  break;
              }
          }
      }
  }
  
    for (int i = 0; i < NUM_CHILDREN; i++) {
      if (pids[i] > 0) {
          kill(pids[i], SIGKILL);
      }
  }


  return 0;
}
