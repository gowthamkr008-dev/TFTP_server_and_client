#include "common.h"
// upload to server

extern int connection_status;
static int send_data_to_server(server_data *ser, packet *pac, unsigned long int block_no)
{
  packet ack;
  for (int i = 0; i < 5; i++) // retry to sending the data
  {
    printf(ORANGE "Data send %ld\n" RESET, pac->data_pack.pack_no);
    send(ser->sock_fd, pac, sizeof(*pac), 0); // send the data packet

    ser->addr_size = sizeof(ser->sock_addr_in);

    while (recv(ser->sock_fd, &ack, sizeof(ack), 0) > 0) // receive the ack
    {
      if (ack.oper_code == ACK && ack.ack.rec_pack_no == block_no)
      {
        return ack.ack.status == SUCCESS ? SUCCESS : FAILURE;
      }
    }
  }
  if (errno == ECONNREFUSED)
  {
    perror("error ");
    connection_status = NOT_CONNECTED;
    return FAILURE;
  }
  printf(BRIGHT_RED "No replay from server\n" RESET);
  return FAILURE;
}

int put(server_data *ser, packet *p)
{
  unsigned long int block_no, n;
  int fd, choice;
  char fname[100];
  struct timeval tim;
  packet ack;
  packet dp; // datapacket

  p->oper_code = WRQ;
  printf(PINK "Enter file name send to server : " RESET); // read the file name
  scanf("%s", fname);
  strcpy(p->req_fil.fname, fname); // copy the file name to the packet

  fd = open(fname, O_RDONLY); // open the file name in read mode
  if (fd == -1)
  {
    perror(BRIGHT_RED "Error :" RESET);
    return FAILURE;
  }

  fstat(fd, &p->req_fil.st); // get the permision of the mode

  printf(PINK "1.Normal\n2.Octet\n3.Netascii\nEnter the mode : " RESET); // get the mode of reading
  scanf("%d", &choice);
  switch (choice) // choose the mode of reading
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
    printf(BRIGHT_RED "Inalid choice\n" RESET);
    return FAILURE;
  }

  tim.tv_sec = 5;
  tim.tv_usec = 0;

  setsockopt(ser->sock_fd, SOL_SOCKET, SO_RCVTIMEO, &tim, sizeof(tim)); // set the time for receive the msg

  send(ser->sock_fd, p, sizeof(*p), 0); // request the writing file

  ser->addr_size = sizeof(ser->sock_addr_in);

  if (recv(ser->sock_fd, &ack, sizeof(ack), 0) < 0) // receive the ack msg
  {
    if (errno == EAGAIN || errno == EWOULDBLOCK)
    {
      printf(BRIGHT_RED "\nRequest timeout\n" RESET);
    }
    else if (errno == ECONNREFUSED)
    {
      perror(BRIGHT_RED "error " RESET);
      connection_status = NOT_CONNECTED;
    }
    return FAILURE;
  }

  if (ack.oper_code == ACK && ack.ack.status == SUCCESS) // check the ack and status
  {
    print_line(5, 'u');
    printf(BRIGHT_VIOLET "Start Uploading" RESET);
    print_line(5, 'd');
  }
  else
  {
    printf(BRIGHT_RED "uploading Fail\n" RESET);
    return FAILURE;
  }
  dp.oper_code = DATA; // set the data as opcode

  if (p->req_fil.mode == NORMAL) // read as the normal mode
  {
    block_no = 1, n;
    do
    {
      n = read(fd, dp.data_pack.data, 512); // read the 512 byte
      if (n < 0)
      {
        perror(BRIGHT_RED "read : " RESET);
        break;
      }
      dp.data_pack.pack_no = block_no;
      dp.data_pack.n_byte = n;

      if (send_data_to_server(ser, &dp, block_no) != SUCCESS) // send the data to the server
      {
        printf(BRIGHT_RED "Uploading fail\n" RESET);
        return FAILURE;
        break;
      }

      block_no++;
    } while (n > 0);
  }
  else if (p->req_fil.mode == OCTET) // read the octet mode
  {
    block_no = 1, n;
    do
    {
      n = read(fd, dp.data_pack.data, 1); // read the 1 byte from the file
      if (n < 0)
      {
        perror(BRIGHT_RED "read : " RESET);
        break;
      }
      dp.data_pack.pack_no = block_no;
      dp.data_pack.n_byte = n;

      if (send_data_to_server(ser, &dp, block_no) != SUCCESS) // send to the server
      {
        printf(BRIGHT_RED "Uploading fail\n" RESET);
        break;
      }
      block_no++;
    } while (n > 0);
  }
  else if (p->req_fil.mode == NETASCII) // read the netascii
  {
    int block_no = 1, n;
    do
    {
      // n = read(fd, dp.data_pack.data, 1);

      n = 0;
      int r_data;
      char ch;
      while (n < 511 && read(fd, &ch, 1) == 1) // read the 512 byte in the if newline before use the \r
      {
        if (ch == '\n')
        {
          dp.data_pack.data[n++] = '\r';
        }
        dp.data_pack.data[n++] = ch;
      }

      if (n < 0)
      {
        perror(BRIGHT_RED "read : " RESET);
        break;
      }
      dp.data_pack.pack_no = block_no;
      dp.data_pack.n_byte = n;

      if (send_data_to_server(ser, &dp, block_no) != SUCCESS) // send the data to the server
      {
        printf(BRIGHT_RED "Transfer file fail\n" RESET);
        break;
      }

      block_no++;
    } while (n > 0);
  }

  print_line(5, 'u');
  printf(BRIGHT_BLUE "File '%s' uploaded successfully", fname);
  print_line(5, 'd');

  close(fd);

  return SUCCESS;
}

/*
 if (n == 0)
      // {
      //   printf("File uploaded succesfully\n");
      // }

*/