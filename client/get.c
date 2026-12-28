#include "common.h"

int get(server_data *s, packet *p)
{
  p->oper_code = RRQ;
  int r_mode;
  char fname[150];
  printf("Enter the file name : ");
  scanf("%s", fname);
  while (getchar() != '\n')
    ;

  strcpy(p->req_fil.fname, fname);
  int choice;
  printf("1.Normal\n2.Octet\n3.Netascii\nEnter the mode :");
  scanf("%d", &choice);
  while (getchar() != '\n')
    ;
  switch (choice)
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
    printf("invalid choice\n");
    return FAILURE;
  }

  struct timeval tim;
  tim.tv_sec = 5; // set for 5 sec for the  wait to replay server
  tim.tv_usec = 0;

  send(s->sock_fd, p, sizeof(*p), 0);

  setsockopt(s->sock_fd, SOL_SOCKET, SO_RCVTIMEO, &tim, sizeof(tim));
  packet ack;
  printf("waiting for ack...\n");
  int rec;
  if (rec = recv(s->sock_fd, &ack, sizeof(ack), 0) < 0)
  {
    if (errno == EAGAIN || errno == EWOULDBLOCK)
    {
      printf("request timeout\n");
    }
    printf("other error \n");
    return FAILURE;
  }

  if (ack.oper_code == ACK)
  {
    if (ack.ack.status == SUCCESS)
    {
      printf("start Writing..\n");
    }
    else if (ack.ack.status == FAILURE)
    {
      printf("%s\n", ack.ack.msg);
      return FAILURE;
    }
  }

  strcpy(p->req_fil.fname, fname);
  p->oper_code = REQUEST;
  printf("mode request send\n");
  send(s->sock_fd, p, sizeof(*p), 0);

  if (rec = recv(s->sock_fd, p, sizeof(*p), 0) < 0)
  {
    if (errno == EAGAIN || errno == EWOULDBLOCK)
    {
      printf("request timeout\n");
    }
    printf("other error \n");
    return FAILURE;
  }

  printf("msg send\n");
  printf("mode : %o\n", p->req_fil.st.st_mode);

  int fd = open(fname, O_CREAT | O_EXCL | O_WRONLY, 0666);
  if (fd == -1)
  {
    if (errno == EEXIST)
    {
      fd = open(fname, O_TRUNC | O_WRONLY, 0666);
    }
    else
    {
      perror("Error ");
      return FAILURE;
    }
  }
  fchmod(fd, p->req_fil.st.st_mode & 0777);
  packet dat;
  int excepted = 1, replay_block_no = 0, retries = 0, n;
  ack.ack.status = SUCCESS;
 
  while (1)
  {
    puts("start write..");
    ack.ack.rec_pack_no =  replay_block_no;
    ack.oper_code = ACK;
    send(s->sock_fd,&ack,sizeof(ack),0);
    puts("data sent");
    if ( (rec = recv(s->sock_fd, &dat, sizeof(dat), 0)) < 0)
    {
      if (++retries == 5)
      {
        printf("request timeout\n");
        close(fd);
        return FAILURE;
      }
      continue;
    }
    else
    {
      printf("data receive\n");
    }
    retries = 0;

    if (dat.oper_code != DATA || dat.data_pack.pack_no != excepted)
    {
      continue;
    }
    n = dat.data_pack.n_byte;

    if (r_mode != NETASCII)
    {
      if (n > 0 && write(fd, dat.data_pack.data, n) != n)
      {
        perror("Error :");
        close(fd);
        return FAILURE;
      }
    }
    else if (r_mode == NETASCII)
    {
      int i = 0;
      for (i = 0; i < n; i++)
      {
        if (dat.data_pack.data[i] == 'r' && dat.data_pack.data[i + 1] == '\n')
        {
          continue;
        }
        if (write(fd, &dat.data_pack.data[i], 1) != 1)
        {
          perror("error : ");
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
      send(s->sock_fd, &ack, sizeof(ack), 0);
      break;
    }
  }

  close(fd);
  // fchmod(fd, p->req_fil.st.st_mode );

  printf("\neverything done %o\n", rec);

  return SUCCESS;
}