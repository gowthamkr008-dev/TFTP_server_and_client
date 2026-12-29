#include "common.h"

int pack_no;

// server
int main(int argc, char *argv[])
{
  if (argc != 3)
  {
    printf("Usage %s <ip address> <port number>\n", argv[0]);
    return FAILURE;
  }

  if (valid_argument(argc, argv) == FAILURE)
  {
    return FAILURE;
  }
  int port = atoi(argv[2]);
  int n;

  packet pac;       // data packed
  server_data serv; // server data

  serv.sock_fd = socket(AF_INET, SOCK_DGRAM, 0);
  if (serv.sock_fd < 0)
  {
    perror("Sockect Error : ");
    return FAILURE;
  }

  serv.sock_addr_in.sin_family = AF_INET;
  serv.sock_addr_in.sin_port = htons(port);
  serv.sock_addr_in.sin_addr.s_addr = inet_addr(argv[1]);

  n = bind(serv.sock_fd, (struct sockaddr *)&serv.sock_addr_in, sizeof(serv.sock_addr_in));
  if (n < 0)
  {
    perror("Bind error ");
    return FAILURE;
  }

  printf("=====================server start=====================\n");

  while (1)
  {

    printf("Waiting....\n");
    serv.addr_size = sizeof(serv.client_addr_in);
    // recvfrom(serv.sock_fd, &pac, sizeof(pac), 0, (struct sockaddr *)&serv.client_addr_in, &serv.addr_size);
    if (recvfrom(serv.sock_fd, &pac, sizeof(pac), 0,(struct sockaddr *)&serv.client_addr_in, &serv.addr_size) < 0)
      continue;

    switch (pac.oper_code)
    {
    case RRQ:
      printf("read request RRQ\n");
      if (read_request(&serv, &pac) == FAILURE)
      {
        pac.ack.status = FAILURE;
      }
      else
      {
        pac.ack.status = SUCCESS;
        pac.oper_code = ACK;
      }
     continue;

    case WRQ:
      printf("Write request WRQ\n");
      if (write_request(&serv, &pac) == FAILURE)
      {
        pac.ack.rec_pack_no = pack_no++;
        pac.ack.status = FAILURE;
        pac.oper_code = ACK;
        pac.ack.status = FAILURE;
      }
      else
      {
        pac.ack.status = SUCCESS;
        pac.oper_code = ACK;
      }
      continue;

    case DATA:
    {
      printf("Data receive without request\n");
      pac.oper_code = ACK;
      pac.ack.rec_pack_no = pack_no++;
      pac.ack.status = ERROR;
    }
    break;

    case TESTING:
    {
      printf("Testing data from client : %s\n", pac.conn_req.reqdata);
      pac.ack.status = SUCCESS;
      pac.oper_code = ACK;
      pac.ack.rec_pack_no = -1;
    }
    break;

    case CONNECT:
    {
      printf("Connect to server\n");
      printf("%s\n", pac.conn_req.reqdata);
      pac.ack.rec_pack_no = pack_no++;
      pac.ack.status = SUCCESS;
    }
    break;

    default:
      pac.oper_code = ACK;
      pac.ack.status = FAILURE;
      break;
    }

    sendto(serv.sock_fd, &pac, sizeof(pac), 0, (struct sockaddr *)&serv.client_addr_in, sizeof(serv.client_addr_in));
    printf("data sent \n");
  }

  return SUCCESS;
}