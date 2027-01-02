#include "common.h"
extern int connection_status;
int testing_server(server_data *serv, packet *pack)
{
  printf("\n");
  char send_data[50];
  printf(PINK "Enter the data for testing : " RESET); // enter the data to send to the server
  scanf("%49[^\n]", send_data);

  strcpy(pack->conn_req.reqdata, send_data);

  pack->oper_code = TESTING;

  // printf("msg send\n");
  // , (struct sockaddr *)&serv->sock_addr_in, sizeof(serv->sock_addr_in)
  send(serv->sock_fd, pack, sizeof(*pack), 0); // send to the server

  struct timeval time;
  time.tv_sec = 5;
  time.tv_usec = 0;

  int sok;
  if ((sok = setsockopt(serv->sock_fd, SOL_SOCKET, SO_RCVTIMEO, &time, sizeof(time))) < 0) // set the timer
  {
    perror(BRIGHT_RED "Set socket Error \n" RESET);
    return FAILURE;
  }

  int rec;
  // printf("ack \n");

  // , (struct sockaddr *)&serv->sock_addr_in, &serv->addr_size)
  if ((rec = recv(serv->sock_fd, pack, sizeof(*pack), 0)) < 0) // receive the ack msg
  {
    if (errno == ECONNREFUSED)
    {
      perror(BRIGHT_RED "error " RESET);
      connection_status = NOT_CONNECTED;
    }
    return FAILURE;
  }

  if (pack->oper_code != ACK)
  {
    if (pack->ack.status != SUCCESS)
    {
      return FAILURE;
    }
  }
  return SUCCESS;
}
