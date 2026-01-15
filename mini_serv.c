#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/select.h>

typedef struct s_client
{
	int id;
	char *msg;
} t_client;

t_client clients[1024]; // need to remember

int max_fd = 0;
int next_id = 0;

fd_set write_set, read_set, all_fd;

char recv_buffer[1000000], send_buffer[1000000];

void	pstr(char *msg)
{
	for (int i = 0; msg[i]; ++i)
		write(2, &msg[i], 1);
}

void	error(char *msg)
{
	if (!msg)
		pstr("fatal error\n");
	else
		pstr(msg);
	exit (1);
}

void	broadcast(int nfd)
{
	for (int fd = 0; fd <= max_fd; ++fd)
	{
		if (FD_ISSET(fd, &write_set) && fd != nfd)
		{
			if (send(fd, &send_buffer, strlen(send_buffer), 0) < 0) // seul send utilise une strlen
				error(NULL);
		}
	}
}

void	add_client(int serv_fd) // add == accept
{
	struct sockaddr_in addr;
	socklen_t len = sizeof(addr);

	int fd = accept(serv_fd, (struct sockaddr*) &addr, &len);
	if (fd < 0)
		error (NULL);

	if (fd > max_fd)
		max_fd = fd;

	clients[fd].id = next_id++;
	clients[fd].msg = calloc(1,1);
	FD_SET(fd, &all_fd); // ajoute le client dans all_fd

	sprintf(send_buffer, "server: client %d just arrived\n", clients[fd].id);
	broadcast(fd);
}

void	remove_client(int fd)
{
	sprintf(send_buffer, "server: client %d just left\n", clients[fd].id);
	broadcast(fd);

	FD_CLR(fd, &all_fd); // enleve le fd du client dans all_fd
	close(fd); // no explication need i think
	free(clients[fd].msg);
	clients[fd].msg = NULL;
}

void	handle_client(int fd) // handle == recv
{
	int r = recv(fd, &recv_buffer, sizeof(recv_buffer), 0);
	if (r <= 0)
	{
		remove_client(fd);
		return ;
	}

	for (int i = 0; i < r; i++)
	{
		int len = strlen(clients[fd].msg);
		clients[fd].msg = realloc(clients[fd].msg, len + 2);
		clients[fd].msg[len] = recv_buffer[i];
		clients[fd].msg[len + 1] = '\0';

		if (recv_buffer[i] == '\n')
		{
			clients[fd].msg[len] = '\0';
			sprintf(send_buffer, "client %d: %s\n", clients[fd].id, clients[fd].msg);
			broadcast(fd);
			free(clients[fd].msg);
			clients[fd].msg = calloc(1,1);
		}
	}
}

int main (int ac, char **av)
{
	if (ac != 2)
		error("Wrong number of arguments\n");
	int serv_fd = socket(AF_INET, SOCK_STREAM, 0);

	if (serv_fd < 0)
		error(NULL);

	struct sockaddr_in server;

	bzero(&server, sizeof(server));
	server.sin_family = AF_INET;
    server.sin_port = htons(atoi(av[1]));
    server.sin_addr.s_addr = htonl(2130706433); // 127.0.0.1

	if (bind(serv_fd, (struct sockaddr *)&server, sizeof(server)) < 0)
		error(NULL);

	if (listen(serv_fd, 10) < 0)
		error(NULL);

	FD_ZERO(&all_fd); // initialise all_fd
	FD_SET(serv_fd, &all_fd);

	max_fd = serv_fd; // update le max_fd

// this is the part where i still should learn well so no exam tomorrow if not mastered well

	while (1)
	{
		read_set = write_set = all_fd;
		if (select(max_fd + 1, &read_set, &write_set, 0, 0) < 0)
			error(NULL);
		for (int fd = 0; fd <= max_fd; fd++)
		{
			if (!FD_ISSET(fd, &read_set))
				continue;

			if (fd == serv_fd)
				add_client(serv_fd);
			else
				handle_client(fd);
		}
	}
}