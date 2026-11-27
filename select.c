#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<unistd.h>
#include<arpa/inet.h>
#include<sys/socket.h>
#include<sys/select.h>
#define PORT 8888
#define MAX_CLIENTS 1024
int main(){
	int server_sock,client_sock;
	struct sockaddr_in server_addr,client_addr;
	socklen_t client_addr_len=sizeof(client_addr);
	server_sock=socket(AF_INET,SOCK_STREAM,0);
	if(server_sock==-1){
		perror("socket create failed");
		exit(EXIT_FAILURE);
	}
	int opt=1;
	setsockopt(server_sock,SOL_SOCKET,SO_REUSEADDR,&opt,sizeof(opt));
	memset(&server_addr,0,sizeof(server_addr));
	server_addr.sin_family=AF_INET;
	server_addr.sin_addr.s_addr=htonl(INADDR_ANY);
	server_addr.sin_port=htons(PORT);
	if(bind(server_sock,(struct sockaddr*)&server_addr,sizeof(server_addr))==-1){
		perror("bind failed");
		close(server_sock);
		exit(EXIT_FAILURE);
	}
	if(listen(server_sock,128)==-1){
		perror("listen failed");
		close(server_sock);
		exit(EXIT_FAILURE);
	}
	printf("Server listening on port%d...\n",PORT);
	fd_set set,oset;
	FD_ZERO(&set);
	FD_SET(server_sock,&set);
	int maxfd=server_sock;
	int client_fds[MAX_CLIENTS];
	for(int i=0;i<MAX_CLIENTS;i++)
		client_fds[i]=-1;
	char buffer[1024];
	struct timeval timeout;
	while(1){
		oset=set;
		timeout.tv_sec=5;
		timeout.tv_usec=0;
		int readnum=select(maxfd+1,&oset,NULL,NULL,&timeout);
		if(readnum<0){
			perror("select error");
			break;
		}
		else if(readnum==0){
			continue;
		}
		if(FD_ISSET(server_sock,&oset)){
			client_sock=accept(server_sock,(struct sockaddr*)&client_addr,&client_addr_len);
			if(client_sock<0){
				perror("accept error");
				continue;
			}
			printf("New connection accepted, sockfd:%d\n",client_sock);
			FD_SET(client_sock,&set);
			int i;
			for(i=0;i<MAX_CLIENTS;i++){
				if(client_fds[i]==-1){
					client_fds[i]=client_sock;
					break;
				}
			}
			if(client_sock>maxfd){
				maxfd=client_sock;
			}
		}
	for(int i=0;i<MAX_CLIENTS;i++){
		int fd=client_fds[i];
		if(fd!=-1&&FD_ISSET(fd,&oset)){
			memset(buffer,0,sizeof(buffer));
			int n=recv(fd,buffer,sizeof(buffer)-1,0);
			if(n>0){
				printf("Received from client%d:%s\n",fd,buffer);
			}
			else if(n==0){
				printf("Client %d disconnected.\n",fd);
				close(fd);
				FD_CLR(fd,&set);
				client_fds[i]=-1;
				if(fd==maxfd){
					while(maxfd>0&&!FD_ISSET(maxfd,&set)){
						maxfd--;
					}
				}
			}
			else{
				perror("recv error");
				close(fd);
				FD_CLR(fd,&set);
				client_fds[i]=-1;
			}
		}
	}
}
close(server_sock);
return 0;
}
