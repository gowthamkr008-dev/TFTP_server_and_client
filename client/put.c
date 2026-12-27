#include "common.h"

static int send_data_to_server(server_data *ser, packet *pac, int block_no)
{
  packet ack;
  for (int i = 0; i < 5; i++)
  {
    printf("data sent\n");
    send(ser->sock_fd, pac, sizeof(*pac), 0);

    ser->addr_size = sizeof(ser->sock_addr_in);

    while (recv(ser->sock_fd, &ack, sizeof(ack), 0) > 0)
    {
      if (ack.oper_code == ACK && ack.ack.rec_pack_no == block_no)
      {
        return ack.ack.status == SUCCESS ? SUCCESS : FAILURE;
      }
    }
  }
  printf("no replay from server\n");
  return FAILURE;
}
int put(server_data *ser, packet *p)
{
  p->oper_code = WRQ;
  printf("enter the file name : ");
  scanf("%s", p->req_fil.fname);
  int fd;

  fd = open(p->req_fil.fname, O_RDONLY);
  if (fd == -1)
  {
    perror("Error ");
    return FAILURE;
  }

  fstat(fd, &p->req_fil.st);

  int choice;
  printf("1.normal\n2.Octet\n3.Netascii\nEnter the mode : ");
  scanf("%d", &choice);
  switch (choice)
  {
  case 1:
    p->req_fil.mode = NORMAL;
    break;

  case 2:
    p->req_fil.mode = OCTET;
    break;
  case 3:
    p->req_fil.mode = NETASCII;
    break;

  default:
    printf("inalid choice\n");
    return FAILURE;
  }

  struct timeval tim;
  tim.tv_sec = 5; // set for 5 sec for the  delay to replay server
  tim.tv_usec = 0;

  setsockopt(ser->sock_fd, SOL_SOCKET, SO_RCVTIMEO, &tim, sizeof(tim));

  // request for the writing file
  send(ser->sock_fd, p, sizeof(*p), 0);

  packet ack = {0};
  ser->addr_size = sizeof(ser->sock_addr_in);

  if (recv(ser->sock_fd, &ack, sizeof(ack), 0) < 0)
  {
    if (errno == EAGAIN || errno == EWOULDBLOCK)
    {
      printf("request timeout\n");
    }
    return FAILURE;
  }

  if (ack.ack.status == SUCCESS)
  {
    printf("start writing\n");
  }
  else
  {
    printf("not writing\n");
    return FAILURE;
  }
  packet dp = {0}; // datapacket
  dp.oper_code = DATA;

  if (p->req_fil.mode == NORMAL)
  {
    int block_no = 1, retries = 0, n;
    do
    {
      n = read(fd, dp.data_pack.data, 512);
      if (n < 0)
      {
        perror("read : ");
        break;
      }
      dp.data_pack.pack_no = block_no;
      dp.data_pack.n_byte = n;

      if (send_data_to_server(ser, &dp, block_no) != SUCCESS)
      {
        printf("transfile file fail\n");
        return FAILURE;
        break;
      }
      if (n == 0)
      {
        printf("file sent\n");
      }
      block_no++;
    } while (n > 0);
  }
  else if (p->req_fil.mode == OCTET)
  {
    int block_no = 1, retries = 0, n;
    do
    {
      n = read(fd, dp.data_pack.data, 1);
      if (n < 0)
      {
        perror("read : ");
        break;
      }
      dp.data_pack.pack_no = block_no;
      dp.data_pack.n_byte = n;

      if (send_data_to_server(ser, &dp, block_no) != SUCCESS)
      {
        printf("transfile file fail\n");
        break;
      }
      if (n == 0)
      {
        printf("file sent\n");
      }
      block_no++;
    } while (n > 0);
  }
  else if (p->req_fil.mode == NETASCII)
  {
    int block_no = 1, retries = 0, n;
    do
    {
      // n = read(fd, dp.data_pack.data, 1);

      n = 0;
      int r_data;
      char ch;
      while (n < 511 && read(fd, &ch, 1) == 1)
      {
        if (ch == '\n')
        {
          dp.data_pack.data[n++] = '\r';
        }
        dp.data_pack.data[n++] = ch;
      }

      if (n < 0)
      {
        perror("read : ");
        break;
      }

      dp.req_fil.mode = NETASCII;
      dp.data_pack.pack_no = block_no;
      dp.data_pack.n_byte = n;

      if (send_data_to_server(ser, &dp, block_no) != SUCCESS)
      {
        printf("transfile file fail\n");
        break;
      }
      if (n == 0)
      {
        printf("file sent\n");
      }
      block_no++;
    } while (n > 0);
  }

  close(fd);
  return SUCCESS;
}