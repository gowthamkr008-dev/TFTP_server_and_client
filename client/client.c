/********************************************************************************************************************************************************************************
Name : K.R.GOWTHAM
Project Name :  Trivial File Transfer Protocol (TFTP)

Description:  The Trivial File Transfer Protocol (TFTP) is a simple way of transferring a file between two systems. This protocol is specified in RFC 1350.This protocol doesn’t 
              support advanced available in FTP (ex: User authentication), typically used in Embedded systems for its smaller footprint and simplicity.
              
              The goal of this project is to understand RFC and implement the protocol in a LAN environment. Eventually this project can be extended for advanced cases like 
              inter-operating with standard TFTP client / servers.

Operation : Connect to server = Connect to the server
            PUT  = upload to the server
            GET  = Download from the server
            Disconnect from server = Disconnect from the server
            Exit = exit the program

*********************************************************************************************************************************************************************************/

#include "common.h"

int connection_status;

// client
int main()
{
  int choice;
  connection_status = NOT_CONNECTED; // initialy set the server is not connected

  int socket_fd;

  server_data serv;
  packet pack;

  do
  {
    print_line(12, 'u');
    printf(BLUE "Main Menu" RESET);
    print_line(12, 'd');

    printf(PEACOCK "1.Connect to the server\n2.Put\n3.Get\n4.Disconnect from the server\n5.exit\nEnter a choice: " RESET);

    scanf("%d", &choice); // enter choice which operation can do by choose the number
    while (getchar() != '\n')
      ;

    switch (choice)
    {
    case 1:
    {                                         // connection request
      if (connection_status == NOT_CONNECTED) // check the status is connected or not if connect print server is already connected
      {
        if (connect_to_server(&serv, &pack) == SUCCESS) // call the function to call the connect to server
        {
          print_line(8, 'u');
          printf(BRIGHT_MAGENTA "Server Connected" RESET);
          print_line(8, 'd');
        }
        else
        {
          print_line(8, 'u');
          printf(BRIGHT_RED "Server Not connected" RESET);
          print_line(8, 'd');
        }
      }
      else
      {
        print_line(5, 'u');
        printf(BRIGHT_RED "Server is already connected" RESET);
        print_line(5, 'd');
      }
    }
    break;

    case 2:
    {
      if (connection_status == CONNECTED)
      {
        print_line(8, 'u');
        printf(BRIGHT_GREEN "Upload to server" RESET);
        print_line(8, 'd');
        if (put(&serv, &pack) == FAILURE) // upload to the server to call the function
        {
          print_line(5, 'u');
          printf(BRIGHT_RED "server Upload fail " RESET);
          print_line(5, 'd');
        }
      }
      else
      {
        print_line(8, 'u');
        printf(BRIGHT_RED "Server Not connected" RESET);
        print_line(8, 'd');
      }
    }
    break;

    case 3:
    {
      if (connection_status == CONNECTED)
      {
        print_line(8, 'u');
        printf(BRIGHT_GREEN "Download from server" RESET);
        print_line(8, 'd');

        if (get(&serv, &pack) == FAILURE) // download file from the server to call the function
        {
          print_line(5, 'u');
          printf(BRIGHT_RED "server Download fail" RESET);
          print_line(5, 'd');
        }
      }
      else
      {
        print_line(8, 'u');
        printf(BRIGHT_RED "Server Not connected" RESET);
        print_line(8, 'd');
      }
    }
    break;

    case 4:
      if (connection_status == CONNECTED)
      {
        print_line(8, 'u');
        printf(BRIGHT_MAGENTA "Server Disconnected" RESET);
        print_line(8, 'd');
        close(serv.sock_fd); // close the server is only when server connected
        serv.sock_fd = -1;
        connection_status = NOT_CONNECTED;
      }
      else
      {
        print_line(8, 'u');
        printf(BRIGHT_RED "Server Not connected" RESET);
        print_line(8, 'd');
      }
      break;

    case 5:
    {
      print_line(5, 'u');
      printf(PURPLE "tata! bye "); // exit the program
      printf("👋" RESET);
      print_line(5, 'd');
      break;
    }
    case 6:
      if (connection_status == CONNECTED)
      {
        if (testing_server(&serv, &pack) == SUCCESS) // testing the server is connected is properly connected or not check the data transfer or not
        {
          print_line(5, 'u');
          printf(BRIGHT_GREEN "Testing pass✅" RESET);
          print_line(5, 'd');
        }
        else
        {
          print_line(5, 'u');
          printf(BRIGHT_RED "Testing Fail❌" RESET);
          print_line(5, 'd');
        }
      }
      else
      {
        print_line(8, 'u');
        printf(BRIGHT_RED "Server Not connected" RESET);
        print_line(8, 'd');
      }

      break;

    default:
      printf(BRIGHT_RED "Invalid choice\n" RESET);
      break;
    }

    printf("\n");
  } while (choice != 5);

  return 0;
}