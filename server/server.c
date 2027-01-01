/********************************************************************************************************************************************************************************
Name : K.R.GOWTHAM
Project Name :  Trivial File Transfer Protocol (TFTP)

Description:  The Trivial File Transfer Protocol (TFTP) is a simple way of transferring a file between two systems. This protocol is specified in RFC 1350.This protocol doesn’t
              support advanced available in FTP (ex: User authentication), typically used in Embedded systems for its smaller footprint and simplicity.

              The goal of this project is to understand RFC and implement the protocol in a LAN environment. Eventually this project can be extended for advanced cases like
              inter-operating with standard TFTP client / servers.
Input : ./a.out 127.0.0.1 4455
                <ip address> <port number>


*********************************************************************************************************************************************************************************/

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

  if (valid_argument(argc, argv) == FAILURE) // check the valid argument or not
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

  while (1) // continously checking
  {

    printf("Waiting....\n");
    serv.addr_size = sizeof(serv.client_addr_in);
    // recvfrom(serv.sock_fd, &pac, sizeof(pac), 0, (struct sockaddr *)&serv.client_addr_in, &serv.addr_size);
    if (recvfrom(serv.sock_fd, &pac, sizeof(pac), 0, (struct sockaddr *)&serv.client_addr_in, &serv.addr_size) < 0) // packet receive from the client
      continue;

    switch (pac.oper_code)
    {
    case RRQ:
      printf("read request RRQ\n");
      if (read_request(&serv, &pac) == FAILURE) // read request from the client
      {
        pac.oper_code = ACK;
        pac.ack.status = FAILURE;
        sendto(serv.sock_fd, &pac, sizeof(pac), 0, (struct sockaddr *)&serv.client_addr_in, sizeof(serv.client_addr_in)); // The failure case of ack
      }
      else
      {
        pac.ack.status = SUCCESS;
        pac.oper_code = ACK;
      }
      continue;

    case WRQ:
      printf("Write request WRQ\n");
      if (write_request(&serv, &pac) == FAILURE) // right request from the client
      {
        pac.ack.rec_pack_no = pack_no++;
        pac.oper_code = ACK;
        pac.ack.status = FAILURE;
        sendto(serv.sock_fd, &pac, sizeof(pac), 0, (struct sockaddr *)&serv.client_addr_in, sizeof(serv.client_addr_in)); // send ack to the client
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
      printf("Testing data from client : %s\n", pac.conn_req.reqdata); // testing the data
      pac.ack.status = SUCCESS;
      pac.oper_code = ACK;
      pac.ack.rec_pack_no = -1;
    }
    break;

    case CONNECT: // connection request
    {
      printf("Connect to server\n");
      printf("%s\n", pac.conn_req.reqdata);
      pac.oper_code = ACK;
      pac.ack.rec_pack_no = pack_no++;
      pac.ack.status = SUCCESS;
    }
    break;

    default:
      pac.oper_code = ACK;
      pac.ack.status = FAILURE;
      break;
    }

    sendto(serv.sock_fd, &pac, sizeof(pac), 0, (struct sockaddr *)&serv.client_addr_in, sizeof(serv.client_addr_in)); // send the ack pack
    printf("data sent \n");
  }

  return SUCCESS;
}