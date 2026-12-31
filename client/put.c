#include "common.h"

static int send_data_to_server(server_data *ser, packet *pac, unsigned long int block_no)
{
  packet ack;
  for (int i = 0; i < 5; i++)
  {
    printf("Data send %ld\n", pac->data_pack.pack_no);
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
  printf("No replay from server\n");
  return FAILURE;
}

int put(server_data *ser, packet *p)
{
  unsigned long int block_no, retries, n;
  int fd, choice;
  char fname[100];
  struct timeval tim;
  packet ack;
  packet dp; // datapacket

  p->oper_code = WRQ;
  printf("Enter file name send to server : ");
  scanf("%s", fname);
  strcpy(p->req_fil.fname, fname);

  fd = open(fname, O_RDONLY);
  if (fd == -1)
  {
    perror("Error :");
    return FAILURE;
  }

  fstat(fd, &p->req_fil.st);

  printf("1.Normal\n2.Octet\n3.Netascii\nEnter the mode : ");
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

  tim.tv_sec = 5; // set for 5 sec for the  delay to replay server
  tim.tv_usec = 0;

  setsockopt(ser->sock_fd, SOL_SOCKET, SO_RCVTIMEO, &tim, sizeof(tim));

  // request for the writing file
  send(ser->sock_fd, p, sizeof(*p), 0);

  ser->addr_size = sizeof(ser->sock_addr_in);

  if (recv(ser->sock_fd, &ack, sizeof(ack), 0) < 0)
  {
    if (errno == EAGAIN || errno == EWOULDBLOCK)
    {
      printf("Request timeout\n");
    }
    return FAILURE;
  }

  if (ack.oper_code == ACK && ack.ack.status == SUCCESS)
  {
    printf("Start Uploading\n");
  }
  else
  {
    printf("reply code=%d status=%d\n", ack.oper_code, ack.ack.status);
    printf("File not uploading\n");
    return FAILURE;
  }
  dp.oper_code = DATA;

  if (p->req_fil.mode == NORMAL)
  {
    block_no = 1, retries = 0, n;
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
        printf("Uploading fail\n");
        return FAILURE;
        break;
      }
      if (n == 0)
      {
        printf("File uploaded succesfully\n");
      }
      block_no++;
    } while (n > 0);
  }
  else if (p->req_fil.mode == OCTET)
  {
    block_no = 1, retries = 0, n;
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
        printf("Uploading fail\n");
        break;
      }
      if (n == 0)
      {
        printf("File uploaded succesfully\n");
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

      // dp.req_fil.mode = NETASCII;
      dp.data_pack.pack_no = block_no;
      dp.data_pack.n_byte = n;

      if (send_data_to_server(ser, &dp, block_no) != SUCCESS)
      {
        printf("Transfer file fail\n");
        break;
      }
      if (n == 0)
      {
        printf("File uploaded succesfully\n");
      }
      block_no++;
    } while (n > 0);
  }

  print_line(5, 'u');
  printf("File '%s' uploaded successfully", fname);
  print_line(5, 'd');

  close(fd);

  return SUCCESS;
}