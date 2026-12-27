#include "common.h"

extern int connection_status;

int connect_to_server(server_data *serv, packet *p)
{
  printf("Enter the ip address : ");
  scanf("%49s", serv->ip);
  while (getchar() != '\n')
    ;
  // printf("%s", serv->ip);

  int count = 0, i = 0;

  while (serv->ip[i] != '\0')
  {
    if (!isdigit(serv->ip[i]) && serv->ip[i] != '.')
    {
      printf("Invalid ip address\n");
      return FAILURE;
    }
    else if (serv->ip[i] == '.' && isdigit(serv->ip[i + 1]))
    {
      count++;
    }
    i++;
  }
  if (count != 3)
  {
    printf("Invalid ip address\n");
    return FAILURE;
  }

  printf("Enter the port number : ");
  scanf("%d", &serv->port_no);
  while (getchar() != '\n')
    ;

  if (serv->port_no < 1024 || serv->port_no > 65525)
  {
    printf("invalid port \n");
    return FAILURE;
  }

  serv->sock_fd = socket(AF_INET, SOCK_DGRAM, 0);
  if (serv->sock_fd < 0)
  {
    perror("Socket error : ");
    return FAILURE;
  }
  serv->sock_addr_in.sin_family = AF_INET;
  serv->sock_addr_in.sin_port = htons(serv->port_no);
  serv->sock_addr_in.sin_addr.s_addr = inet_addr(serv->ip);

  strcpy(p->conn_req.reqdata, "Server connection");

  p->oper_code = CONNECT;

  struct sockaddr_in add;

  if (connect(serv->sock_fd, (struct sockaddr *)&serv->sock_addr_in, sizeof(serv->sock_addr_in)) < 0)
  {
    perror("connect");
    return FAILURE;
  }

  send(serv->sock_fd, p, sizeof(struct packet), 0);

  struct timeval time;
  time.tv_sec = 5;
  time.tv_usec = 0;

  if (setsockopt(serv->sock_fd, SOL_SOCKET, SO_RCVTIMEO, &time, sizeof(time)) < 0)
  {
    return FAILURE;
  }
  serv->addr_size = sizeof(add);
  if (recv(serv->sock_fd, p, sizeof(struct packet), 0) < 0)
  {
    if (errno == EAGAIN || errno == EWOULDBLOCK)
    {
      printf("Request timeout\n");
    }
    return FAILURE;
  }

  connection_status = CONNECTED;
  return SUCCESS;
}
