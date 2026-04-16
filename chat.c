#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h> //close()
#include <arpa/inet.h> //sockaddr_in socket inet_addr
#include <pthread.h> //pthread
#include <semaphore.h> //sem_t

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

    while((len = recv(my_sock, buffer, sizeof(buffer)-1, 0)) > 0)//local typing 
    {
        buffer[len] = '\0';
        char big_buffer[1200];
        int big_len = sprintf(big_buffer, "User%d: %s", my_id+1, buffer);

        sem_wait(&lock);//critical section
        if(client_socks[1-my_id] != -1)
            send(client_socks[1-my_id], big_buffer, big_len, 0);//send to the other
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

    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &(int){1}, sizeof(int));

    sem_init(&lock, 0, 1);
    server_sock = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    bind(server_sock, (struct sockaddr *)&server, sizeof(server));
    listen(server_sock, 2);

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