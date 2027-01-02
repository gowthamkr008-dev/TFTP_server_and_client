#include "common.h"

extern int connection_status;

int connect_to_server(server_data *serv, packet *p)
{
  printf("\n");
  printf(PINK "Enter the ip address : " RESET);
  scanf("%49s", serv->ip); // enter the IP address
  while (getchar() != '\n')
    ;

  int count = 0, i = 0;

  while (serv->ip[i] != '\0') // check the valid ip address or not
  {
    if (!isdigit(serv->ip[i]) && serv->ip[i] != '.')
    {
      printf(BRIGHT_RED "Invalid ip address\n" RESET);
      return FAILURE;
    }
    else if (serv->ip[i] == '.' && isdigit(serv->ip[i + 1]))
    {
      count++;
    }
    i++;
  }
  if (count != 3) // check the number of dot in the ipaddress
  {
    printf(BRIGHT_RED "Invalid ip address\n" RESET);
    return FAILURE;
  }

  printf(PINK "Enter the port number : " RESET); // enter the port number
  scanf("%d", &serv->port_no);
  while (getchar() != '\n')
    ;

  if (serv->port_no < 1024 || serv->port_no > 65525) // port number with in the range
  {
    printf(BRIGHT_RED "Invalid port \n" RESET);
    return FAILURE;
  }

  serv->sock_fd = socket(AF_INET, SOCK_DGRAM, 0);
  if (serv->sock_fd < 0)
  {
    perror(BRIGHT_RED "Socket error : " RESET);
    return FAILURE;
  }
  serv->sock_addr_in.sin_family = AF_INET;
  serv->sock_addr_in.sin_port = htons(serv->port_no);
  serv->sock_addr_in.sin_addr.s_addr = inet_addr(serv->ip);

  strcpy(p->conn_req.reqdata, "Server connection");

  p->oper_code = CONNECT;

  struct sockaddr_in add;

  if (connect(serv->sock_fd, (struct sockaddr *)&serv->sock_addr_in, sizeof(serv->sock_addr_in)) < 0) // connect ot the server
  {
    perror(BRIGHT_RED "Connect" RESET);
    return FAILURE;
  }

  send(serv->sock_fd, p, sizeof(struct packet), 0); // sent the packet

  struct timeval time;
  time.tv_sec = 5;
  time.tv_usec = 0;

  if (setsockopt(serv->sock_fd, SOL_SOCKET, SO_RCVTIMEO, &time, sizeof(time)) < 0) // set the time for the receive msg
  {
    perror(BRIGHT_RED "setcocket error : " RESET);
    return FAILURE;
  }
  serv->addr_size = sizeof(add);
  if (recv(serv->sock_fd, p, sizeof(struct packet), 0) < 0) // ack msg
  {
    if (errno == ECONNREFUSED)
    {
      perror("error ");
      connection_status = FAILURE;
    }
    if (errno == EAGAIN || errno == EWOULDBLOCK)
    {
      printf(BRIGHT_RED "Request timeout\n" RESET);
    }
    return FAILURE;
  }

  connection_status = CONNECTED;
  return SUCCESS;
}
