#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <semaphore.h>

#define PORT 6013

int client_socks[2] = {-1};
int client_count = 0;//numbers of users
sem_t lock;

void *handle_client(void *arg)
{
    int my_id = *(int *)arg;
    int my_sock = client_socks[my_id];
    char buffer[1024];
    int len;

    while((len = recv(my_sock, buffer, sizeof(buffer)-1, 0)) > 0)
    {
        buffer[len] = '\0';

        sem_wait(&lock);//critical section
        if(client_socks[1-my_id] != -1)
            send(client_socks[1-my_id], buffer, len, 0);
        sem_post(&lock);//critical section
    }

    close(my_sock);
    client_socks[my_id] = -1;
    pthread_exit(NULL);
}

int main()
{
    int server_sock, new_sock, c;
    struct sockaddr_in server, client;
    pthread_t threads[2];
    int ids[2] = {0, 1};

    sem_init(&lock, 0, 1);
    server_sock = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    bind(server_sock, (struct sockaddr *)&server, sizeof(server));

    printf("等待兩人連線......\n");

    while(client_count < 2)
    {
        c = sizeof(struct sockaddr_in);
        new_sock = accept(server_sock, (struct sockaddr *)&client, (socklen_t*)&c);

        client_socks[client_count] = new_sock;
        pthread_create(&threads[client_count], NULL, handle_client, &ids[client_count]);

        printf("使用者 %d 已經連線\n", client_count+1);
        client_count++;
    }

    // 等待兩個人都聊完
    pthread_join(threads[0], NULL);
    pthread_join(threads[1], NULL);
    
    sem_destroy(&lock);
    close(server_sock);
    return 0;
}