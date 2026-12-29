#include "common.h"

int connection_status;

// client
int main()
{
  int choice;
  connection_status = NOT_CONNECTED;
  char *menu = "";

  int socket_fd;

  server_data serv;
  packet pack;

  do
  {
    print_line(12, 'u');
    printf(BLUE "Main Menu"RESET);
    print_line(12, 'd');

    printf("1.Connect to the server\n2.Put\n3.Get\n4.Disconnect from the server\n5.exit\nEnter a choice: ");

    scanf("%d", &choice);
    while (getchar() != '\n')
      ;

    switch (choice)
    {
    case 1:
    { // connection request
      if (connection_status == NOT_CONNECTED)
      {
        if (connect_to_server(&serv, &pack) == SUCCESS)
        {
          print_line(8, 'u');
          printf("Server Conncted");
          print_line(8, 'd');
        }
        else
        {
          print_line(8, 'u');
          printf("Server Not connected");
          print_line(8, 'd');
        }
      }
      else
      {
        print_line(5, 'u');
        printf("Server is already connected");
        print_line(5, 'd');
      }
    }
    break;

    case 2:
    {
      if (connection_status == CONNECTED)
      {
        print_line(8, 'u');
        printf("Upload to server");
        print_line(8, 'd');
        if (put(&serv, &pack) == FAILURE)
        {
          printf("server writing fail \n");
        }
      }
      else
      {
        printf("server is not connected\n");
      }
    }
    break;

    case 3:
    {
      if (connection_status == CONNECTED)
      {
        print_line(8, 'u');
        printf("Download from server");
        print_line(8, 'd');

        if (get(&serv, &pack) == FAILURE)
        {
          printf("server Download fail\n");
        }
      }
      else
      {
        print_line(8, 'u');
        printf("server is not connected");
        print_line(8, 'd');
      }
    }
    break;

      break;

    case 4:
      if (connection_status == CONNECTED)
      {
        close(serv.sock_fd);
        serv.sock_fd = -1;
        connection_status = NOT_CONNECTED;
      }
      else
      {
        print_line(8, 'u');
        printf("server is not connected");
        print_line(8, 'd');
      }
      break;

    case 5:
    {
      printf("tata! bye ");
      printf("👋");
      break;
    }
    case 6:
      if (testing_server(&serv, &pack) == SUCCESS)
      {
        printf("Testing pass✅\n");
      }
      else
      {
        print_line(5, 'u');
        printf("Server fail to communicate");
        print_line(5, 'd');
      }

      break;

    default:
      printf("Invalid choice\n");
      break;
    }

    printf("\n");
  } while (choice != 5);

  return 0;
}