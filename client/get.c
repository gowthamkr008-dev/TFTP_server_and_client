#include "common.h"

extern int connection_status;
int get(server_data *s, packet *p)
{

  p->oper_code = RRQ;
  int r_mode;
  char fname[150];
  printf(PINK "Enter the file name : " RESET); // enter the file name
  scanf("%s", fname);
  while (getchar() != '\n')
    ;

  strcpy(p->req_fil.fname, fname);
  int choice;
  printf(PINK "1.Normal\n2.Octet\n3.Netascii\nEnter the mode : " RESET); // enter the mode of reading
  scanf("%d", &choice);
  while (getchar() != '\n')
    ;
  switch (choice) // choose as per user enter the mode
  {
  case 1:
    p->req_fil.mode = NORMAL;
    r_mode = NORMAL;
    break;
  case 2:
    p->req_fil.mode = OCTET;
    r_mode = OCTET;
    break;
  case 3:
    p->req_fil.mode = NETASCII;
    r_mode = NETASCII;
    break;

  default:
    printf(BRIGHT_RED "Invalid choice\n" RESET);
    return FAILURE;
  }

  struct timeval tim;
  tim.tv_sec = 5; // set for 5 sec for the  wait to replay server
  tim.tv_usec = 0;

  send(s->sock_fd, p, sizeof(*p), 0); // send the request to the server

  setsockopt(s->sock_fd, SOL_SOCKET, SO_RCVTIMEO, &tim, sizeof(tim)); // set the timer for 5 sec
  packet ack;
  // printf("waiting for ack...\n");
  int rec;
  if ((rec = recv(s->sock_fd, &ack, sizeof(ack), 0)) < 0) // ack msg receive
  {
    if (errno == ECONNREFUSED)
    {
      perror("error ");
      connection_status = NOT_CONNECTED;
      return FAILURE;
    }
    if (errno == EAGAIN || errno == EWOULDBLOCK)
    {
      printf(BRIGHT_RED "Request timeout\n" RESET);
    }
    return FAILURE;
  }

  if (ack.oper_code == ACK) // check received msg is ack or not
  {
    if (ack.ack.status != SUCCESS) // check the status of ack
    {
      printf(BRIGHT_RED "%s\n" RESET, ack.ack.msg);
      return FAILURE;
    }
  }
  else
  {
    printf(BRIGHT_RED "Acknowledgement fail\n" RESET);
    return FAILURE;
  }

  strcpy(p->req_fil.fname, fname);
  p->oper_code = REQUEST;
  send(s->sock_fd, p, sizeof(*p), 0); // send the mode of permision request

  if ((rec = recv(s->sock_fd, p, sizeof(*p), 0)) < 0) // receive the mode permision  request
  {
    if (errno == EAGAIN || errno == EWOULDBLOCK)
    {
      printf(BRIGHT_RED "Request timeout\n" RESET);
    }
    else if (errno == ECONNREFUSED)
    {
      connection_status = NOT_CONNECTED;
      perror(BRIGHT_RED "Error :" RESET);
    }
    return FAILURE;
  }

  // printf("msg send\n");
  // printf("mode : %o\n", p->req_fil.st.st_mode);

  remove(fname); // remove the file

  int fd = open(fname, O_CREAT | O_EXCL | O_WRONLY, 0666); // open the file
  if (fd == -1)
  {
    // if (errno == EEXIST)
    // {
    //   fd = open(fname, O_TRUNC | O_WRONLY);
    //   if (fd == -1 && errno == EACCES)
    //   {
    //     if (chmod(fname, 0644) == 0) /* make it writable */
    //       fd = open(fname, O_TRUNC | O_WRONLY);
    //   }
    //   else
    //   {
    //     perror(BRIGHT_RED "error " RESET);
    //     return FAILURE;
    //   }
    perror(BRIGHT_RED "error " RESET);
    return FAILURE;
  }
  // else
  // {
  //   perror(BRIGHT_RED "Error " RESET);
  //   return FAILURE;
  // }
  // }
  fchmod(fd, (p->req_fil.st.st_mode & 0777)); // change the file mode permision

  packet dat;
  unsigned long int excepted = 1, replay_block_no = 0, retries = 0, n;
  ack.ack.status = SUCCESS;
  print_line(5, 'u');
  printf(BRIGHT_VIOLET "Start Download" RESET);
  print_line(5, 'd');

  while (1)
  {
    ack.ack.rec_pack_no = replay_block_no;
    ack.oper_code = ACK;
    send(s->sock_fd, &ack, sizeof(ack), 0);                 // send the ack
    if ((rec = recv(s->sock_fd, &dat, sizeof(dat), 0)) < 0) // data receive
    {
      if (errno == ECONNREFUSED)
      {
        connection_status = NOT_CONNECTED;
        perror("error ");
        return FAILURE;
      }
      if (++retries == 5) // retry upto the 5 times
      {
        printf(BRIGHT_RED "Request timeout\n" RESET);
        close(fd);
        return FAILURE;
      }
      continue;
    }
    else
    {
      printf(BROWN "data receive %ld\n" RESET, dat.data_pack.pack_no);
    }
    retries = 0;

    if (dat.oper_code != DATA || dat.data_pack.pack_no != excepted)
    {
      continue;
    }
    n = dat.data_pack.n_byte;

    if (r_mode != NETASCII) // mode of reading is not a netascii mode
    {
      if (n > 0 && write(fd, dat.data_pack.data, n) != n) // write to the file
      {
        perror(BRIGHT_RED "Error :" RESET);
        close(fd);
        return FAILURE;
      }
    }
    else if (r_mode == NETASCII) // the reading mode is netascii write a data by data
    {
      int i = 0;
      for (i = 0; i < n; i++)
      {
        if (i + 1 < n && dat.data_pack.data[i] == '\r' && dat.data_pack.data[i + 1] == '\n')
        {
          continue;
        }
        if (write(fd, &dat.data_pack.data[i], 1) != 1) // write to the file
        {
          perror(BRIGHT_RED "error : " RESET);
          close(fd);
          return FAILURE;
        }
      }
    }
    replay_block_no = excepted++;
    if (n == 0)
    {
      ack.ack.status = SUCCESS;
      ack.ack.rec_pack_no = replay_block_no;
      send(s->sock_fd, &ack, sizeof(ack), 0); // send ack msg the file is fully completed transfer
      break;
    }
  }

  close(fd);

  print_line(5, 'u');
  printf(BRIGHT_BLUE "File '%s' downloaded successfully" RESET, fname);
  print_line(5, 'd');

  return SUCCESS;
}