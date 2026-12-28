#ifndef TFTP
#define TFTP

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>

typedef struct packet
{

  int oper_code;
  union
  {
    struct conn_req
    {
      char reqdata[50];
    } conn_req;
    struct request_file
    {
      char fname[150];
      struct stat st;
      int mode;
    } req_fil;

    struct data
    {
      char data[513];
      int pack_no;
      int n_byte;
    } data_pack;
    struct ack
    {
      int status;
      int rec_pack_no;
      char msg[100];
    } ack;
  };
} packet;

typedef struct server_pac
{
  struct sockaddr_in sock_addr_in;
  socklen_t addr_size;
  int sock_fd;
  char ip[50];
  int port_no;
} server_data;

typedef enum
{
  RRQ = 15,
  WRQ,
  DATA,
  ACK,
  TESTING,
  CONNECT,
  REQUEST,
  START_R
} op_code;

typedef enum
{
  NORMAL = 1,
  OCTET = 2,
  NETASCII = 3
} mode;

#define SUCCESS 0
#define FAILURE -1

#define CONNECTED 4
#define NOT_CONNECTED 5

int connect_to_server(server_data *serv, packet *p);
int put(server_data *ser, packet *p);
int testing_server(server_data *serv, packet *pack);
int get(server_data *serv,packet *pac);

// void test_server( server_data * serv,struct packet *pack);

#endif