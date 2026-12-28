#include "common.h"

int pack_no;

// server
int main(int argc, char *argv[])
{
  if (argc != 3)
  {
    printf("usage <ip address> <portno>\n");
    return FAILURE;
  }

  if (valid_argument(argc, argv) == FAILURE)
  {
    return FAILURE;
  }
  int port = atoi(argv[2]);
  int n;

  packet pac;
  server_data serv;

  serv.sock_fd = socket(AF_INET, SOCK_DGRAM, 0);
  if (serv.sock_fd < 0)
  {
    perror("sockect Error : ");
    return -1;
  }

  serv.sock_addr_in.sin_family = AF_INET;
  serv.sock_addr_in.sin_port = htons(port);
  serv.sock_addr_in.sin_addr.s_addr = inet_addr(argv[1]);

  n = bind(serv.sock_fd, (struct sockaddr *)&serv.sock_addr_in, sizeof(serv.sock_addr_in));
  if (n < 0)
  {
    perror("Bind error ");
    return -1;
  }

  while (1)
  {
    
    printf("waiting.....\n");
    serv.addr_size = sizeof(serv.client_addr_in);
    recvfrom(serv.sock_fd, &pac, sizeof(pac), 0, (struct sockaddr *)&serv.client_addr_in, &serv.addr_size);

    // pac.ack.status = SUCCESS;

    switch (pac.oper_code)
    {
    case RRQ:
      printf("RRQ Read reqest from the server to client\n");
      if(read_request(&serv,&pac) == FAILURE ){
        pac.ack.status = FAILURE;
      }
      break;

    case WRQ:
      printf("WRQ write request from the client to server\n");
      if (write_request(&serv, &pac) == FAILURE)
      {
        pac.ack.rec_pack_no = pack_no++;
        pac.ack.status = FAILURE;
        pac.oper_code = ACK;
        pac.ack.status = FAILURE;
      }
      break;

    case DATA:
      printf("data for send pr receive\n");
      break;

    case TESTING:
      printf("Testing from the server : %s\n",pac.conn_req.reqdata);
      pac.ack.status = SUCCESS;
      pac.oper_code = ACK;
      pac.ack.rec_pack_no = -1;
      break;

    case CONNECT:
      printf("connect to the server\n");
      printf("%s\n", pac.conn_req.reqdata);
      pac.ack.rec_pack_no = pack_no++;
      pac.ack.status = SUCCESS;
      break;

    default:
      pac.ack.status FAILURE;
      break;
    }

    sendto(serv.sock_fd, &pac, sizeof(pac), 0, (struct sockaddr *)&serv.client_addr_in, sizeof(serv.client_addr_in));
    printf("data sent \n");
  }

  return SUCCESS;
}