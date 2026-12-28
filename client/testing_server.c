#include "common.h"

int testing_server(server_data *serv, packet *pack)
{
  char send_data[50];
  printf("enter the data : ");
  scanf("%49[^\n]", send_data);

  strcpy(pack->conn_req.reqdata, send_data);

  pack->oper_code = TESTING;

  sendto(serv->sock_fd, pack, sizeof(*pack), 0, (struct sockaddr *)&serv->sock_addr_in, sizeof(serv->sock_addr_in));

  struct timeval time;
  time.tv_sec = 5;
  time.tv_usec = 0;

  if (setsockopt(serv->sock_fd, SOL_SOCKET, SO_RCVTIMEO, &time, sizeof(time)) < 0)
  {
    perror("Request timeout \n");
    return FAILURE;
  }

  recvfrom(serv->sock_fd, pack, sizeof(*pack), 0, (struct sockaddr *)&serv->sock_addr_in, &serv->addr_size);

  printf("from server : %d\n", pack->ack.rec_pack_no);
  printf("status form server : %d\n", pack->ack.status);
  return SUCCESS;
}
