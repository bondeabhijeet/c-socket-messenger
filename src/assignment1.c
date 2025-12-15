/**
 * @assignment1
 * @author  Abhijeet Sanjiv Bonde, Abhinna Manandhar <abhinnam@buffalo.edu> <abonde@buffalo.edu>
 * @version 1.0
 *
 * @section LICENSE
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details at
 * http://www.gnu.org/copyleft/gpl.html
 *
 * @section DESCRIPTION
 *
 * This contains the main function. Add further description here....
 */

// We are enabling POSIX and GNU features to use extra system functions.
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE

/**
 * We are including all the needed headers which are needed to work with input/output,
 * memory, sockets, files, and networking.
 */ 
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/select.h>
#include <fcntl.h>

/**
 * Here we are defining all the headers that we have created which has global function 
 * declarations, logging functions, and some helper functions and service layer logics.
 */
#include "../include/global.h"
#include "../include/logger.h"
#include "../include/services.h"



// Here we initialize flags that are required for further use.
#ifndef Reuse_Port_Flag
#define Reuse_Port_Flag 15
#endif

// Here we are defining a small macro which is used to compute minimum of 2 values.
#define min(a, b)(((a) < (b)) ? (a) : (b))

// INITIALISE GLOBAL VARIABLES
struct host *Create_New_Client = NULL;
struct host *clients = NULL;
struct host *localhost = NULL;
struct host *server = NULL; // this is used only by the clients to store server info
int yes = 1; // this is used for setsockopt

/***  CLIENT LISTENER INITIALISATION ***/
int Hearer_Reg_For_Client()
{
    int Hearer = 0;
    int status;
    struct addrinfo Display_Hinter;
    struct addrinfo *Temp_LocalHost = NULL;
    struct addrinfo *Temp_Storage = NULL;

    // get a socket and bind it
    memset(&Display_Hinter, 0, sizeof(Display_Hinter));
    Display_Hinter.ai_family = AF_UNSPEC;
    Display_Hinter.ai_socktype = SOCK_STREAM;
    Display_Hinter.ai_flags = AI_PASSIVE;

    status = getaddrinfo(NULL, localhost->Network_Port_Num, &Display_Hinter, &Temp_LocalHost);
    if (status != 0)
    {
        exit(EXIT_FAILURE);
    }

    for (Temp_Storage = Temp_LocalHost; Temp_Storage != NULL; Temp_Storage = Temp_Storage->ai_next)
    {
        Hearer = socket(Temp_Storage->ai_family, Temp_Storage->ai_socktype, Temp_Storage->ai_protocol);
        if (Hearer < 0)
        {
            continue;
        }
        setsockopt(Hearer, SOL_SOCKET, Reuse_Port_Flag, &yes, sizeof(int));
        setsockopt(Hearer, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int));
        if (bind(Hearer, Temp_Storage->ai_addr, Temp_Storage->ai_addrlen) < 0)
        {
            close(Hearer);
            continue;
        }
        break;
    }

    // exit if could not bind
    if (Temp_Storage == NULL)
    {
        exit(EXIT_FAILURE);
    }

    // listen
    if (listen(Hearer, 10) == -1)
    {
        exit(EXIT_FAILURE);
    }

    localhost->fd = Hearer;

    freeaddrinfo(Temp_LocalHost);

    return Hearer;
}

/***  HOST INITIALISATION ***/
void Initialize_Host(int IsMainServer, char *port) {
    localhost = malloc(sizeof(struct host));
    memcpy(localhost->Network_Port_Num, port, sizeof(localhost->Network_Port_Num));
    localhost->IsMainServer = IsMainServer;
    Set_Hostname_IP_For_Host(localhost);
    if (IsMainServer) {
        Initialize_Server();
    } else {
        Initialize_Client();
    }
}


/***  SERVER INITIALISATION ***/
void Initialize_Server() {
    int Hearer = 0;
    int status;
    struct addrinfo Display_Hinter;
    struct addrinfo *Temp_LocalHost = NULL;
    struct addrinfo *Temp_Storage = NULL;

    // get a socket and bind it
    memset(&Display_Hinter, 0, sizeof(Display_Hinter));
    Display_Hinter.ai_family = AF_UNSPEC;
    Display_Hinter.ai_socktype = SOCK_STREAM;
    Display_Hinter.ai_flags = AI_PASSIVE;
    status = getaddrinfo(NULL, localhost->Network_Port_Num, &Display_Hinter, &Temp_LocalHost);
    if (status != 0) {
        exit(EXIT_FAILURE);
    }

    for (Temp_Storage = Temp_LocalHost; Temp_Storage != NULL; Temp_Storage = Temp_Storage->ai_next) {
        Hearer = socket(Temp_Storage->ai_family, Temp_Storage->ai_socktype, Temp_Storage->ai_protocol);
        if (Hearer < 0) {
            continue;
        }
        setsockopt(Hearer, SOL_SOCKET, Reuse_Port_Flag, &yes, sizeof(int));
        setsockopt(Hearer, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int));
        if (bind(Hearer, Temp_Storage->ai_addr, Temp_Storage->ai_addrlen) < 0) {
            close(Hearer);
            continue;
        }
        break;
    }

    // exit if could not bind
    if (Temp_Storage == NULL) {
        exit(EXIT_FAILURE);
    }

    // listen
    if (listen(Hearer, 10) == -1) {
        exit(EXIT_FAILURE);
    }

    // assign Hearer to localhost fd
    localhost->fd = Hearer;

    freeaddrinfo(Temp_LocalHost);

    // Now we have a listener_fd. We add it to the Primary_Control list of fds along with stdin.
    fd_set Primary_Control; // Primary_Control file descriptor list
    fd_set Read_File_D; // Temporary file descriptor list for select()
    FD_ZERO(&Primary_Control); // clear the Primary_Control and Temporary sets
    FD_ZERO(&Read_File_D);
    FD_SET(Hearer, &Primary_Control); // Add Hearer to the Primary_Control list
    FD_SET(STDIN, &Primary_Control); // Add STDIN to the Primary_Control list
    int Maximum_File_Desc = Hearer > STDIN ? Hearer : STDIN; // maximum file descriptor number. initialised to Hearer    
    
    // variable initialisations
    int File_D_New_Client; // newly accept()ed socket descriptor
    struct sockaddr_storage Address_For_New_Client; // client address
    socklen_t Length_Of_New_Address; // address length
    char Buffer_For_Data[BUFFER_CAPACITY_MAXIMUM_B]; // buffer for client data
    int Buffer_For_Data_B; // holds number of bytes received and stored in Buffer_For_Data
    char IP_For_New_Client[INET6_ADDRSTRLEN]; // holds the ip of the new client
    int fd;

    // main loop
    while (1) {
        Read_File_D = Primary_Control; // make a copy of Primary_Control set
        if (select(Maximum_File_Desc + 1, &Read_File_D, NULL, NULL, NULL) == -1) {
            exit(EXIT_FAILURE);
        }

        // run through the existing connections looking for data to read
        for (fd = 0; fd <= Maximum_File_Desc; fd++) {
            if (FD_ISSET(fd, &Read_File_D)) {
                // if fd == Hearer, a new connection has come in.
                if (fd == Hearer) {
                    Length_Of_New_Address = sizeof(Address_For_New_Client);
                    File_D_New_Client = accept(Hearer, (struct sockaddr *)&Address_For_New_Client, &Length_Of_New_Address);

                    if (File_D_New_Client != -1) {
                        // We register the new client onto our system here.
                        // We store the new client details here. We will assign the values later when the 
                        // client sends more information about itself like the hostname
                        Create_New_Client = malloc(sizeof(struct host));
                        FD_SET(File_D_New_Client, &Primary_Control); // add to Primary_Control set
                        if (File_D_New_Client > Maximum_File_Desc) { // keep track of the max
                            Maximum_File_Desc = File_D_New_Client;
                        }
                        memcpy(Create_New_Client->ip_addr,
                            inet_ntop(
                                Address_For_New_Client.ss_family,
                                Get_Addr_In_For_Host((struct sockaddr *)&Address_For_New_Client), // even though Address_For_New_Client is of type sockaddr_storage, they can be cast into each other. Refer beej docs.
                                IP_For_New_Client,
                                INET6_ADDRSTRLEN
                            ), sizeof(Create_New_Client->ip_addr));
                        Create_New_Client->fd = File_D_New_Client;
                        Create_New_Client->MessageCountSent = 0;
                        Create_New_Client->MessageCountReceived = 0;
                        Create_New_Client->IsUserLoggedIn = 1;
                        Create_New_Client->next_host = NULL;
                        Create_New_Client->blocked = NULL;
                    }
                    fflush(stdout);
                } else if (fd == STDIN) {
                    // handle data from standard input
                    char * Directive = (char * ) malloc(sizeof(char) * BUFFER_CAPACITY_MAXIMUM_B);
                    memset(Directive, '\0', BUFFER_CAPACITY_MAXIMUM_B);
                    if (fgets(Directive, BUFFER_CAPACITY_MAXIMUM_B - 1, stdin) == NULL) { // -1 because of new line
                    } else {
                        Perform_Command(Directive, fd);
                    }
                    fflush(stdout);
                } else {
                    // handle data from a client
                    Buffer_For_Data_B = recv(fd, Buffer_For_Data, sizeof(Buffer_For_Data), 0);
                    if (Buffer_For_Data_B == 0) {
                        close(fd); // Close the connection
                        FD_CLR(fd, &Primary_Control); // Remove the fd from Primary_Control set
                    } else if (Buffer_For_Data_B == -1) {
                        close(fd); // Close the connection
                        FD_CLR(fd, &Primary_Control); // Remove the fd from Primary_Control set
                    } else {
                        Perform_Command(Buffer_For_Data, fd);
                    }
                    fflush(stdout);
                }
            }
        }
    }
    return;
}

/***  CLIENT INITIALISATION ***/
void Initialize_Client() {
    // TODO: modularise
    Hearer_Reg_For_Client(&localhost);
    while (1) {
        // handle data from standard input
        char * Directive = (char * ) malloc(sizeof(char) * BUFFER_CAPACITY_MAXIMUM_B);
        memset(Directive, '\0', BUFFER_CAPACITY_MAXIMUM_B);
        if (fgets(Directive, BUFFER_CAPACITY_MAXIMUM_B, stdin) != NULL) {
            Perform_Command(Directive, STDIN);
        }
    }
}



/***  EXECUTE COMMANDS ***/
void Perform_Command(char Directive[], int File_Des_Client_Request) {
    Perform_Command_For_Host(Directive, File_Des_Client_Request);
    if (localhost -> IsMainServer) {
        Perform_Command_For_Server(Directive, File_Des_Client_Request);
    } else {
        Perform_Command_For_Client(Directive);
    }
    fflush(stdout);
}

/***  EXECUTE HOST COMMANDS (COMMAND SHELL COMMANDS) ***/
void Perform_Command_For_Host(char Directive[], int File_Des_Client_Request) {
    if (strstr(Directive, "AUTHOR") != NULL) {
        Print_For_Author_Host();
    } else if (strstr(Directive, "IP") != NULL) {
        Print_IP_For_Host(localhost);
    } else if (strstr(Directive, "PORT") != NULL) {
        Print_Port_For_Host(localhost);
    }
    fflush(stdout);
}

/***  EXECUTE SERVER COMMANDS ***/
void Perform_Command_For_Server(char Directive[], int File_Des_Client_Request) {
    if (strstr(Directive, "LIST") != NULL) {
        Print_Client_List_For_Clients();
    } else if (strstr(Directive, "STATISTICS") != NULL) {
        Print_Statistics_For_Server();
    } else if (strstr(Directive, "BLOCKED") != NULL) {
        char IP_Address_For_Client_D[BUFFER_CAPACITY];
        sscanf(Directive, "BLOCKED %s", IP_Address_For_Client_D);
        Print_Blocked_For_Server(IP_Address_For_Client_D);
    } else if (strstr(Directive, "LOGIN") != NULL) {
        char Hostname_For_Client_D[BUFFER_CAPACITY], Port_For_Client_D[BUFFER_CAPACITY], IP_Address_For_Client_D[BUFFER_CAPACITY];
        sscanf(Directive, "LOGIN %s %s %s", IP_Address_For_Client_D, Port_For_Client_D, Hostname_For_Client_D);
        Handler_For_Server_Login(IP_Address_For_Client_D, Port_For_Client_D, Hostname_For_Client_D, File_Des_Client_Request);
    } else if (strstr(Directive, "BROADCAST") != NULL) {
        char Message[BUFFER_CAPACITY_MAXIMUM_B];
        int Numberth_Command = 10;
        int Numberth_Message = 0;
        while (Directive[Numberth_Command] != '\0') {
            Message[Numberth_Message] = Directive[Numberth_Command];
            Numberth_Command += 1;
            Numberth_Message += 1;
        }
        Message[Numberth_Message - 1] = '\0';
        Broadcast_Handler_For_Server(Message, File_Des_Client_Request);
    } else if (strstr(Directive, "REFRESH") != NULL) {
        Refresh_List_For_Server(File_Des_Client_Request);
    } else if (strstr(Directive, "SEND") != NULL) {
        char IP_Address_For_Client_D[BUFFER_CAPACITY], Message[BUFFER_CAPACITY];
        int Numberth_Command = 5;
        int Buf_Pos = 0;
        while (Directive[Numberth_Command] != ' ') {
            IP_Address_For_Client_D[Buf_Pos] = Directive[Numberth_Command];
            Numberth_Command += 1;
            Buf_Pos += 1;
        }
        IP_Address_For_Client_D[Buf_Pos] = '\0';
        Numberth_Command++;
        int Numberth_Message = 0;
        while (Directive[Numberth_Command] != '\0') {
            Message[Numberth_Message] = Directive[Numberth_Command];
            Numberth_Command += 1;
            Numberth_Message += 1;
        }
        Message[Numberth_Message - 1] = '\0'; // Remove new line
        Send_Handler_For_Server(IP_Address_For_Client_D, Message, File_Des_Client_Request);
    } else if (strstr(Directive, "UNBLOCK") != NULL) {
        Blocking_And_Unblocking_For_Server(Directive, 0, File_Des_Client_Request);
    } else if (strstr(Directive, "BLOCK") != NULL) {
        Blocking_And_Unblocking_For_Server(Directive, 1, File_Des_Client_Request);
    } else if (strstr(Directive, "LOGOUT") != NULL) {
        Logout_Handler_For_Server(File_Des_Client_Request);
    } else if (strstr(Directive, "EXIT") != NULL) {
        Exit_Handler_For_Server(File_Des_Client_Request);
    }
    fflush(stdout);
}

/***  EXECUTE CLIENT COMMANDS ***/
void Perform_Command_For_Client(char Directive[]) {
    if (strstr(Directive, "LIST") != NULL) {
        if (localhost -> IsUserLoggedIn) {
            Print_Client_List_For_Clients();
        } else {
            cse4589_print_and_log("[LIST:ERROR]\n");
            cse4589_print_and_log("[LIST:END]\n");
        }
    } else if (strstr(Directive, "SUCCESSLOGIN") != NULL) {
        cse4589_print_and_log("[LOGIN:SUCCESS]\n");
        cse4589_print_and_log("[LOGIN:END]\n");
    } else if (strstr(Directive, "ERRORLOGIN") != NULL) {
        cse4589_print_and_log("[LOGIN:ERROR]\n");
        cse4589_print_and_log("[LOGIN:END]\n");
    } else if (strstr(Directive, "SUCCESSLOGOUT") != NULL) {
        localhost -> IsUserLoggedIn = 0;
        cse4589_print_and_log("[LOGOUT:SUCCESS]\n");
        cse4589_print_and_log("[LOGOUT:END]\n");
    } else if (strstr(Directive, "ERRORLOGOUT") != NULL) {
        cse4589_print_and_log("[LOGOUT:ERROR]\n");
        cse4589_print_and_log("[LOGOUT:END]\n");
    } else if (strstr(Directive, "SUCCESSBROADCAST") != NULL) {
        cse4589_print_and_log("[BROADCAST:SUCCESS]\n");
        cse4589_print_and_log("[BROADCAST:END]\n");
    } else if (strstr(Directive, "SUCCESSUNBLOCK") != NULL) {
        cse4589_print_and_log("[UNBLOCK:SUCCESS]\n");
        cse4589_print_and_log("[UNBLOCK:END]\n");
    } else if (strstr(Directive, "SUCCESSBLOCK") != NULL) {
        cse4589_print_and_log("[BLOCK:SUCCESS]\n");
        cse4589_print_and_log("[BLOCK:END]\n");
    } else if (strstr(Directive, "ERRORUNBLOCK") != NULL) {
        cse4589_print_and_log("[UNBLOCK:ERROR]\n");
        cse4589_print_and_log("[UNBLOCK:END]\n");
    } else if (strstr(Directive, "ERRORBLOCK") != NULL) {
        cse4589_print_and_log("[BLOCK:ERROR]\n");
        cse4589_print_and_log("[BLOCK:END]\n");
    } else if (strstr(Directive, "SUCCESSSEND") != NULL) {
        cse4589_print_and_log("[SEND:SUCCESS]\n");
        cse4589_print_and_log("[SEND:END]\n");
    } else if (strstr(Directive, "LOGIN") != NULL) { // takes two arguments server ip and server port
        char IP_Of_Server[BUFFER_CAPACITY], PORT_Of_Server[BUFFER_CAPACITY];
        int Numberth_Command = 6;
        int Buf_Pos = 0;
        while (Directive[Numberth_Command] != ' ' && Buf_Pos < 256) {
            IP_Of_Server[Buf_Pos] = Directive[Numberth_Command];
            Numberth_Command += 1;
            Buf_Pos += 1;
        }
        IP_Of_Server[Buf_Pos] = '\0';

        Numberth_Command += 1;
        int pi = 0;
        while (Directive[Numberth_Command] != '\0') {
            PORT_Of_Server[pi] = Directive[Numberth_Command];
            Numberth_Command += 1;
            pi += 1;
        }
        PORT_Of_Server[pi - 1] = '\0'; // REMOVE THE NEW LINE
        Login_For_Client(IP_Of_Server, PORT_Of_Server);
    } else if (strstr(Directive, "REFRESHRESPONSE") != NULL) {
        Refresh_List_For_Client(Directive);
    } else if (strstr(Directive, "REFRESH") != NULL) {
        if (localhost -> IsUserLoggedIn) {
            Perform_Send_For_Host(server -> fd, "REFRESH\n");
        } else {
            cse4589_print_and_log("[REFRESH:ERROR]\n");
            cse4589_print_and_log("[REFRESH:END]\n");
        }
    } else if (strstr(Directive, "SEND") != NULL) {
        if (localhost -> IsUserLoggedIn) {
            Send_For_Client(Directive);
        } else {
            cse4589_print_and_log("[SEND:ERROR]\n");
            cse4589_print_and_log("[SEND:END]\n");
        }
    } else if (strstr(Directive, "RECEIVE") != NULL) {
        char IP_Address_For_Client_D[BUFFER_CAPACITY], Message[BUFFER_CAPACITY_MAXIMUM_B];
        int Numberth_Command = 8;
        int Buf_Pos = 0;
        while (Directive[Numberth_Command] != ' ' && Buf_Pos < 256) {
            IP_Address_For_Client_D[Buf_Pos] = Directive[Numberth_Command];
            Numberth_Command += 1;
            Buf_Pos += 1;
        }
        IP_Address_For_Client_D[Buf_Pos] = '\0';

        Numberth_Command += 1;
        int Numberth_Message = 0;
        while (Directive[Numberth_Command] != '\0') {
            Message[Numberth_Message] = Directive[Numberth_Command];
            Numberth_Command += 1;
            Numberth_Message += 1;
        }
        Message[Numberth_Message - 1] = '\0'; // REMOVE THE NEW LINE
        Receive_Handler_For_Client(IP_Address_For_Client_D, Message);
    } else if (strstr(Directive, "BROADCAST") != NULL) {
        if (localhost -> IsUserLoggedIn) {
            Perform_Send_For_Host(server -> fd, Directive);
        } else {
            cse4589_print_and_log("[BROADCAST:ERROR]\n");
            cse4589_print_and_log("[BROADCAST:END]\n");
        }
    } else if (strstr(Directive, "UNBLOCK") != NULL) {
        if (localhost -> IsUserLoggedIn) {
            Blocking_And_Unblocking_For_Client(Directive, 0);
        } else {
            cse4589_print_and_log("[UNBLOCK:ERROR]\n");
            cse4589_print_and_log("[UNBLOCK:END]\n");
        }
    } else if (strstr(Directive, "BLOCK") != NULL) {
        if (localhost -> IsUserLoggedIn) {
            Blocking_And_Unblocking_For_Client(Directive, 1);
        } else {
            cse4589_print_and_log("[BLOCK:ERROR]\n");
            cse4589_print_and_log("[BLOCK:END]\n");
        }
    } else if (strstr(Directive, "LOGOUT") != NULL) {
        if (localhost -> IsUserLoggedIn) {
            Perform_Send_For_Host(server -> fd, Directive);
        } else {
            cse4589_print_and_log("[LOGOUT:ERROR]\n");
            cse4589_print_and_log("[LOGOUT:END]\n");
        }
    } else if (strstr(Directive, "EXIT") != NULL) {
        Exit_Handler_For_Client();
    }
    fflush(stdout);
}


/***  PRINT LIST OF CLIENTS (_LIST COMMAND) ***/
void Print_Client_List_For_Clients() {
    cse4589_print_and_log("[LIST:SUCCESS]\n");

    struct host * Temporary = clients;
    int Identity = 1;
    while (Temporary != NULL) {
        // SUSPICIOUS FOR REFRESH
        if (Temporary -> IsUserLoggedIn) {
            cse4589_print_and_log("%-5d%-35s%-20s%-8s\n", Identity, Temporary -> hostname, Temporary -> ip_addr, (Temporary -> Network_Port_Num));
            Identity = Identity + 1;
        }
        Temporary = Temporary -> next_host;
    }

    cse4589_print_and_log("[LIST:END]\n");
}

/***  PRINT STATISTICS ***/
void Print_Statistics_For_Server() {
    cse4589_print_and_log("[STATISTICS:SUCCESS]\n");

    struct host * Temporary = clients;
    int Identity = 1;
    while (Temporary != NULL) {
        cse4589_print_and_log("%-5d%-35s%-8d%-8d%-8s\n", Identity, Temporary -> hostname, Temporary -> MessageCountSent, Temporary -> MessageCountReceived, Temporary -> IsUserLoggedIn ? "logged-in" : "logged-out");
        Identity = Identity + 1;
        Temporary = Temporary -> next_host;
    }

    cse4589_print_and_log("[STATISTICS:END]\n");
}

/***  CONNECT TO SERVER FROM CLIENT SIDE ***/
int Connect_Client_To_Server(char IP_Of_Server[], char PORT_Of_Server[]) {
    server = malloc(sizeof(struct host));
    memcpy(server->ip_addr, IP_Of_Server, sizeof(server->ip_addr));
    memcpy(server->Network_Port_Num, PORT_Of_Server, sizeof(server->Network_Port_Num));
    int server_fd = 0;
    int status;
    struct addrinfo Display_Hinter;
    struct addrinfo *Server_I = NULL;
    struct addrinfo *Temp_Storage = NULL;

    // get a socket and bind it
    memset(&Display_Hinter, 0, sizeof(Display_Hinter));
    Display_Hinter.ai_family = AF_UNSPEC;
    Display_Hinter.ai_socktype = SOCK_STREAM;
    Display_Hinter.ai_flags = AI_PASSIVE;
    status = getaddrinfo(server->ip_addr, server->Network_Port_Num, &Display_Hinter, &Server_I);
    if (status != 0) {
        return 0;
    }

    for (Temp_Storage = Server_I; Temp_Storage != NULL; Temp_Storage = Temp_Storage->ai_next) {
        server_fd = socket(Temp_Storage->ai_family, Temp_Storage->ai_socktype, Temp_Storage->ai_protocol);
        if (server_fd < 0) {
            continue;
        }
        setsockopt(server_fd, SOL_SOCKET, Reuse_Port_Flag, &yes, sizeof(int));
        setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int));
        if (connect(server_fd, Temp_Storage->ai_addr, Temp_Storage->ai_addrlen) < 0) {
            close(server_fd);
            continue;
        }
        break;
    }

    // exit if could not bind
    if (Temp_Storage == NULL) {
        return 0;
    }

    server->fd = server_fd;

    freeaddrinfo(Server_I);

    // Initialize a Hearer as well to listen for P2P connections
    int Hearer = 0;
    struct addrinfo *Temp_LocalHost = NULL;
    status = getaddrinfo(NULL, localhost->Network_Port_Num, &Display_Hinter, &Temp_LocalHost);
    if (status != 0) {
        return 0;
    }

    for (Temp_Storage = Temp_LocalHost; Temp_Storage != NULL; Temp_Storage = Temp_Storage->ai_next) {
        Hearer = socket(Temp_Storage->ai_family, Temp_Storage->ai_socktype, Temp_Storage->ai_protocol);
        if (Hearer < 0) {
            continue;
        }
        setsockopt(Hearer, SOL_SOCKET, Reuse_Port_Flag, &yes, sizeof(int));
        setsockopt(Hearer, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int));

        if (bind(Hearer, Temp_Storage->ai_addr, Temp_Storage->ai_addrlen) < 0) {
            close(Hearer);
            continue;
        }
        break;
    }

    // exit if could not bind
    if (Temp_Storage == NULL) {
        return 0;
    }

    // listen
    if (listen(Hearer, 10) == -1) {
        return 0;
    }

    localhost->fd = Hearer;

    freeaddrinfo(Temp_LocalHost);

    return 1;
}

/** LOGIN CLIENT TO SERVER **/
void Login_For_Client(char IP_Of_Server[], char PORT_Of_Server[]) {

    // Register the server if it's their first time. Client, will store,
    // server information
    if (IP_Of_Server == NULL || PORT_Of_Server == NULL) {
        cse4589_print_and_log("[LOGIN:ERROR]\n");
        cse4589_print_and_log("[LOGIN:END]\n");
        return;
    }
    if (server == NULL) {
        if (!Check_Valid_IP_Host(IP_Of_Server) || Connect_Client_To_Server(IP_Of_Server, PORT_Of_Server) == 0) {
            cse4589_print_and_log("[LOGIN:ERROR]\n");
            cse4589_print_and_log("[LOGIN:END]\n");
            return;
        }
    } else {
        if (strstr(server->ip_addr, IP_Of_Server) == NULL || strstr(server->Network_Port_Num, PORT_Of_Server) == NULL) {
            cse4589_print_and_log("[LOGIN:ERROR]\n");
            cse4589_print_and_log("[LOGIN:END]\n");
            return;
        }
    }

    // At this point the localhost has successfully logged in
    // we need to make sure everything reflects this

    // The client will send a login Message to server with it's details here
    localhost->IsUserLoggedIn = 1;

    char msg[BUFFER_CAPACITY * 4];
    sprintf(msg, "LOGIN %s %s %s\n", localhost->ip_addr, localhost->Network_Port_Num, localhost->hostname);
    Perform_Send_For_Host(server->fd, msg);

    // Now we have a server_fd. We add it to the Primary_Control list of fds along with stdin.
    fd_set Primary_Control; // Primary_Control file descriptor list
    fd_set Read_File_D; // Temporary file descriptor list for select()
    FD_ZERO(&Primary_Control); // clear the Primary_Control and Temporary sets
    FD_ZERO(&Read_File_D);
    FD_SET(server->fd, &Primary_Control); // Add server->fd to the Primary_Control list
    FD_SET(STDIN, &Primary_Control); // Add STDIN to the Primary_Control list
    FD_SET(localhost->fd, &Primary_Control);
    int Maximum_File_Desc = server->fd > STDIN ? server->fd : STDIN; // maximum file descriptor number. initialised to Hearer    
    Maximum_File_Desc = Maximum_File_Desc > localhost->fd ? Maximum_File_Desc : localhost->fd;
    
    // variable initialisations
    char Buffer_For_Data[BUFFER_CAPACITY_MAXIMUM_B]; // buffer for client data
    int Buffer_For_Data_B; // holds number of bytes received and stored in Buffer_For_Data
    int fd;
    struct sockaddr_storage new_peer_addr; // client address
    socklen_t Length_Of_New_Address = sizeof(new_peer_addr);

    // main loop
    while (localhost->IsUserLoggedIn) {
        Read_File_D = Primary_Control; // make a copy of Primary_Control set
        if (select(Maximum_File_Desc + 1, &Read_File_D, NULL, NULL, NULL) == -1) {
            exit(EXIT_FAILURE);
        }

        // run through the existing connections looking for data to read
        for (fd = 0; fd <= Maximum_File_Desc; fd++) {
            if (FD_ISSET(fd, &Read_File_D)) {
                // if fd == Hearer, a new connection has come in.

                if (fd == server->fd) {
                    // handle data from the server
                    Buffer_For_Data_B = recv(fd, Buffer_For_Data, sizeof(Buffer_For_Data), 0);
                    if (Buffer_For_Data_B == 0) {
                        close(fd); // Close the connection
                        FD_CLR(fd, &Primary_Control); // Remove the fd from Primary_Control set
                    } else if (Buffer_For_Data_B == -1) {
                        close(fd); // Close the connection
                        FD_CLR(fd, &Primary_Control); // Remove the fd from Primary_Control set
                    } else {
                        Perform_Command(Buffer_For_Data, fd);
                    }
                } else if (fd == STDIN) {
                    // handle data from standard input
                    char *Directive = (char *)malloc(sizeof(char) * BUFFER_CAPACITY_MAXIMUM_B);
                    memset(Directive, '\0', BUFFER_CAPACITY_MAXIMUM_B);
                    if (fgets(Directive, BUFFER_CAPACITY_MAXIMUM_B - 1, stdin) != NULL) {
                        Perform_Command(Directive, STDIN);
                    }
                }
            }
        }

        fflush(stdout);
    }

    return;
}

/** HANDLE LOGIN ON SERVER SIDE (REGISTER THE CLIENT AND SEND LIST OF CLIENTS BACK TO IT) **/
void Handler_For_Server_Login(char IP_Address_For_Client_D[], char Port_For_Client_D[], char Hostname_For_Client_D[], int File_Des_Client_Request) {
    char Return_Message_From_Client[BUFFER_CAPACITY_MAXIMUM_B] = "REFRESHRESPONSE FIRST\n";
    struct host * Temporary = clients;
    int Is_Recent = 1;
    struct host * Client_Requesting = malloc(sizeof(struct host));

    while (Temporary != NULL) {
        if (Temporary -> fd == File_Des_Client_Request) {
            Client_Requesting = Temporary;
            Is_Recent = 0;
            break;
        }
        Temporary = Temporary -> next_host;
    }

    if (Is_Recent) {
        memcpy(Create_New_Client -> hostname, Hostname_For_Client_D, sizeof(Create_New_Client -> hostname));
        memcpy(Create_New_Client -> Network_Port_Num, Port_For_Client_D, sizeof(Create_New_Client -> Network_Port_Num));
        Client_Requesting = Create_New_Client;
        int client_port_value = atoi(Port_For_Client_D);
        if (clients == NULL) {
            clients = malloc(sizeof(struct host));
            clients = Create_New_Client;
        } else if (client_port_value < atoi(clients -> Network_Port_Num)) {
            Create_New_Client -> next_host = clients;
            clients = Create_New_Client;
        } else {
            struct host * Temporary = clients;
            while (Temporary -> next_host != NULL && atoi(Temporary -> next_host -> Network_Port_Num) < client_port_value) {
                Temporary = Temporary -> next_host;
            }
            Create_New_Client -> next_host = Temporary -> next_host;
            Temporary -> next_host = Create_New_Client;
        }

    } else {
        Client_Requesting -> IsUserLoggedIn = 1;
    }

    Temporary = clients;
    while (Temporary != NULL) {
        if (Temporary -> IsUserLoggedIn) {
            char clientString[BUFFER_CAPACITY * 4];
            sprintf(clientString, "%s %s %s\n", Temporary -> ip_addr, Temporary -> Network_Port_Num, Temporary -> hostname);
            strcat(Return_Message_From_Client, clientString);
        }
        Temporary = Temporary -> next_host;
    }

    strcat(Return_Message_From_Client, "ENDREFRESH\n");
    struct Message * Temporary_Message = Client_Requesting -> PendingMessages;
    char Received[BUFFER_CAPACITY_MAXIMUM_B * 3];

    while (Temporary_Message != NULL) {
        Client_Requesting -> MessageCountReceived++;
        sprintf(Received, "RECEIVE %s %s    ", Temporary_Message -> ReceivedFromClient -> ip_addr, Temporary_Message -> text);
        strcat(Return_Message_From_Client, Received);

        if (!Temporary_Message -> is_broadcast) {
            cse4589_print_and_log("[RELAYED:SUCCESS]\n");
            cse4589_print_and_log("msg from:%s, to:%s\n[msg]:%s\n", Temporary_Message -> ReceivedFromClient -> ip_addr, Client_Requesting -> ip_addr, Temporary_Message -> text);
            cse4589_print_and_log("[RELAYED:END]\n");
        }
        Temporary_Message = Temporary_Message -> next_message;
    }
    Perform_Send_For_Host(File_Des_Client_Request, Return_Message_From_Client);
    Client_Requesting -> PendingMessages = Temporary_Message;
}

/** REFRESH LIST OF CLIENTS **/
void Refresh_List_For_Client(char String_Of_List_Client[]) {
    char * received = strstr(String_Of_List_Client, "RECEIVE");
    int Receive_I = received - String_Of_List_Client, Numberth_Command = 0;
    char Directive[BUFFER_CAPACITY];
    int Counter_B = 0;
    while (received != NULL && Receive_I < strlen(String_Of_List_Client)) {
        if (String_Of_List_Client[Receive_I] == ' ')
            Counter_B++;
        else
            Counter_B = 0;
        Directive[Numberth_Command] = String_Of_List_Client[Receive_I];
        if (Counter_B == 4) {
            Directive[Numberth_Command - 3] = '\0';
            strcat(Directive, "\n");
            Perform_Command_For_Client(Directive);
            Numberth_Command = -1;
        }
        Numberth_Command++;
        Receive_I++;
    }
    int Refresh_Flag = 0;
    clients = malloc(sizeof(struct host));
    struct host * head = clients;
    const char Delim[2] = "\n";
    char * token = strtok(String_Of_List_Client, Delim);
    if (strstr(token, "NOTFIRST")) {
        Refresh_Flag = 1;
    }
    if (token != NULL) {
        token = strtok(NULL, Delim);
        char IP_Address_For_Client_D[BUFFER_CAPACITY], Port_For_Client_D[BUFFER_CAPACITY], Hostname_For_Client_D[BUFFER_CAPACITY];
        while (token != NULL) {
            if (strstr(token, "ENDREFRESH") != NULL) {
                break;
            }
            struct host * Create_New_Client = malloc(sizeof(struct host));
            sscanf(token, "%s %s %s\n", IP_Address_For_Client_D, Port_For_Client_D, Hostname_For_Client_D);
            token = strtok(NULL, Delim);
            memcpy(Create_New_Client -> Network_Port_Num, Port_For_Client_D, sizeof(Create_New_Client -> Network_Port_Num));
            memcpy(Create_New_Client -> ip_addr, IP_Address_For_Client_D, sizeof(Create_New_Client -> ip_addr));
            memcpy(Create_New_Client -> hostname, Hostname_For_Client_D, sizeof(Create_New_Client -> hostname));
            Create_New_Client -> IsUserLoggedIn = 1;
            clients -> next_host = Create_New_Client;
            clients = clients -> next_host;
        }
        clients = head -> next_host;
    }
    if (Refresh_Flag) {
        cse4589_print_and_log("[REFRESH:SUCCESS]\n");
        cse4589_print_and_log("[REFRESH:END]\n");
    } else {
        Perform_Command_For_Client("SUCCESSLOGIN");
    }
}

/** SERVER HANDLE REFRESH REQUEST FROM CLIENTS **/
void Refresh_List_For_Server(int File_Des_Client_Request) {
    char String_Of_List_Client[BUFFER_CAPACITY_MAXIMUM_B] = "REFRESHRESPONSE NOTFIRST\n";
    struct host * Temporary = clients;
    while (Temporary != NULL) {
        if (Temporary -> IsUserLoggedIn) {
            char clientString[BUFFER_CAPACITY * 4];
            sprintf(clientString, "%s %s %s\n", Temporary -> ip_addr, Temporary -> Network_Port_Num, Temporary -> hostname);
            strcat(String_Of_List_Client, clientString);
        }
        Temporary = Temporary -> next_host;
    }
    strcat(String_Of_List_Client, "ENDREFRESH\n");
    Perform_Send_For_Host(File_Des_Client_Request, String_Of_List_Client);
}

/** SERVER HANDLE SEND REQUEST FROM CLIENTS **/
void Send_Handler_For_Server(char IP_Address_For_Client_D[], char msg[], int File_Des_Client_Request) {

    char Received[BUFFER_CAPACITY * 4];
    struct host * Temporary = clients;
    struct host * ReceivedFromClient = malloc(sizeof(struct host)), * Send_To_Client_I = malloc(sizeof(struct host));;
    while (Temporary != NULL) {
        if (strstr(IP_Address_For_Client_D, Temporary -> ip_addr) != NULL) {
            Send_To_Client_I = Temporary;
        }
        if (File_Des_Client_Request == Temporary -> fd) {
            ReceivedFromClient = Temporary;
        }
        Temporary = Temporary -> next_host;
    }
    if (Send_To_Client_I == NULL || ReceivedFromClient == NULL) {
        // TODO: CHECK IF THIS IS REQUIRED
        cse4589_print_and_log("[RELAYED:ERROR]\n");
        cse4589_print_and_log("[RELAYED:END]\n");

        return;
    }

    ReceivedFromClient -> MessageCountSent++;
    // CHECK IF SENDER IS BLOCKED (FROM IS BLOCKED BY TO)

    int Blocked_Flag = 0;

    Temporary = Send_To_Client_I -> blocked;
    while (Temporary != NULL) {
        if (strstr(ReceivedFromClient -> ip_addr, Temporary -> ip_addr) != NULL) {
            Blocked_Flag = 1;
            break;
        }
        Temporary = Temporary -> next_host;
    }
    Perform_Send_For_Host(ReceivedFromClient -> fd, "SUCCESSSEND\n");
    if (Blocked_Flag) {
        cse4589_print_and_log("[RELAYED:SUCCESS]\n");
        cse4589_print_and_log("msg from:%s, to:%s\n[msg]:%s\n", ReceivedFromClient -> ip_addr, Send_To_Client_I -> ip_addr, msg);
        cse4589_print_and_log("[RELAYED:END]\n");
        Perform_Send_For_Host(ReceivedFromClient -> fd, "SUCCESSSEND\n");
        return;
    }

    if (Send_To_Client_I -> IsUserLoggedIn) {
        Send_To_Client_I -> MessageCountReceived++;
        sprintf(Received, "RECEIVE %s %s\n", ReceivedFromClient -> ip_addr, msg);
        Perform_Send_For_Host(Send_To_Client_I -> fd, Received);

        cse4589_print_and_log("[RELAYED:SUCCESS]\n");
        cse4589_print_and_log("msg from:%s, to:%s\n[msg]:%s\n", ReceivedFromClient -> ip_addr, Send_To_Client_I -> ip_addr, msg);
        cse4589_print_and_log("[RELAYED:END]\n");
    } else {
        struct Message * Latest_Message = malloc(sizeof(struct Message));
        memcpy(Latest_Message -> text, msg, sizeof(Latest_Message -> text));
        Latest_Message -> ReceivedFromClient = ReceivedFromClient;
        Latest_Message -> is_broadcast = 0;
        if (Send_To_Client_I -> PendingMessages == NULL) {
            Send_To_Client_I -> PendingMessages = Latest_Message;
        } else {
            struct Message * Temporary_Message = Send_To_Client_I -> PendingMessages;
            while (Temporary_Message -> next_message != NULL) {
                Temporary_Message = Temporary_Message -> next_message;
            }
            Temporary_Message -> next_message = Latest_Message;
        }
    }

}

/** CLIENT SEND MESSAGE **/
void Send_For_Client(char Directive[]) {
    char IP_Address_For_Client_D[BUFFER_CAPACITY];
    int Numberth_Command = 5;
    int Buf_Pos = 0;
    while (Directive[Numberth_Command] != ' ') {
        IP_Address_For_Client_D[Buf_Pos] = Directive[Numberth_Command];
        Numberth_Command += 1;
        Buf_Pos += 1;
    }
    IP_Address_For_Client_D[Buf_Pos] = '\0';
    if (!Check_Valid_IP_Host(IP_Address_For_Client_D)) {
        cse4589_print_and_log("[SEND:ERROR]\n");
        cse4589_print_and_log("[SEND:END]\n");
        return;
    }
    struct host * Temporary = clients;
    while (Temporary != NULL) {
        if (strstr(Temporary -> ip_addr, IP_Address_For_Client_D) != NULL) {
            Perform_Send_For_Host(server -> fd, Directive);
            break;
        }
        Temporary = Temporary -> next_host;
    }
    if (Temporary == NULL) {
        cse4589_print_and_log("[SEND:ERROR]\n");
        cse4589_print_and_log("[SEND:END]\n");
    }
}

/** CLIENT RECEIVE MESSAGE **/
void Receive_Handler_For_Client(char IP_Address_For_Client_D[], char msg[]) {
    cse4589_print_and_log("[RECEIVED:SUCCESS]\n");
    cse4589_print_and_log("msg from:%s\n[msg]:%s\n", IP_Address_For_Client_D, msg);
    cse4589_print_and_log("[RECEIVED:END]\n");
}

/** SERVER HANDLE BROADCAST REQUEST FROM CLIENT **/
void Broadcast_Handler_For_Server(char msg[], int File_Des_Client_Request) {
    struct host * Temporary = clients;
    struct host * ReceivedFromClient = malloc(sizeof(struct host));
    while (Temporary != NULL) {
        if (File_Des_Client_Request == Temporary -> fd) {
            ReceivedFromClient = Temporary;
        }
        Temporary = Temporary -> next_host;
    }
    struct host * Send_To_Client_I = clients;
    int Identity = 1;
    ReceivedFromClient -> MessageCountSent++;
    while (Send_To_Client_I != NULL) {
        if (Send_To_Client_I -> fd == File_Des_Client_Request) {
            Send_To_Client_I = Send_To_Client_I -> next_host;
            continue;
        }

        int Blocked_Flag = 0;

        struct host * Temporary_Blocked = Send_To_Client_I -> blocked;
        while (Temporary_Blocked != NULL) {
            if (Temporary_Blocked -> fd == File_Des_Client_Request) {
                Blocked_Flag = 1;
                break;
            }
            Temporary_Blocked = Temporary_Blocked -> next_host;
        }

        if (Blocked_Flag) {
            Send_To_Client_I = Send_To_Client_I -> next_host;
            continue;
        }

        char Received[BUFFER_CAPACITY * 4];

        if (Send_To_Client_I -> IsUserLoggedIn) {
            Send_To_Client_I -> MessageCountReceived++;
            sprintf(Received, "RECEIVE %s %s\n", ReceivedFromClient -> ip_addr, msg);
            Perform_Send_For_Host(Send_To_Client_I -> fd, Received);
        } else {
            struct Message * Latest_Message = malloc(sizeof(struct Message));
            memcpy(Latest_Message -> text, msg, sizeof(Latest_Message -> text));
            Latest_Message -> ReceivedFromClient = ReceivedFromClient;
            Latest_Message -> is_broadcast = 1;
            if (Send_To_Client_I -> PendingMessages == NULL) {
                Send_To_Client_I -> PendingMessages = Latest_Message;
            } else {
                struct Message * Temporary_Message = Send_To_Client_I -> PendingMessages;
                while (Temporary_Message -> next_message != NULL) {
                    Temporary_Message = Temporary_Message -> next_message;
                }
                Temporary_Message -> next_message = Latest_Message;
            }
        }
        Send_To_Client_I = Send_To_Client_I -> next_host;
    }

    cse4589_print_and_log("[RELAYED:SUCCESS]\n");
    cse4589_print_and_log("msg from:%s, to:255.255.255.255\n[msg]:%s\n", ReceivedFromClient -> ip_addr, msg);
    cse4589_print_and_log("[RELAYED:END]\n");
    Perform_Send_For_Host(ReceivedFromClient -> fd, "SUCCESSBROADCAST\n");
}

/** BLOCK OR UNBLOCK **/
void Blocking_And_Unblocking_For_Client(char Directive[], int Is_It_Blocked) {
    char IP_Address_For_Client_D[BUFFER_CAPACITY];
    if (Is_It_Blocked) {
        sscanf(Directive, "BLOCK %s\n", IP_Address_For_Client_D);
    } else {
        sscanf(Directive, "UNBLOCK %s\n", IP_Address_For_Client_D);
    }

    // To check if its in the LIST
    struct host * Temporary = clients;
    while (Temporary != NULL) {
        if (strstr(IP_Address_For_Client_D, Temporary -> ip_addr) != NULL) {
            break;
        }
        Temporary = Temporary -> next_host;
    }
    struct host * Blocked_Clientt = Temporary;

    // To check if it's already blocked
    Temporary = localhost -> blocked;
    while (Temporary != NULL) {
        if (strstr(IP_Address_For_Client_D, Temporary -> ip_addr) != NULL) {
            break;
        }
        Temporary = Temporary -> next_host;
    }
    struct host * Blocked_Clientt_P = Temporary;

    if (Blocked_Clientt != NULL && Blocked_Clientt_P == NULL && Is_It_Blocked) {
        struct host * Block_New_Client = malloc(sizeof(struct host));
        memcpy(Block_New_Client -> ip_addr, Blocked_Clientt -> ip_addr, sizeof(Block_New_Client -> ip_addr));
        memcpy(Block_New_Client -> Network_Port_Num, Blocked_Clientt -> Network_Port_Num, sizeof(Block_New_Client -> Network_Port_Num));
        memcpy(Block_New_Client -> hostname, Blocked_Clientt -> hostname, sizeof(Block_New_Client -> hostname));
        Block_New_Client -> fd = Blocked_Clientt -> fd;
        Block_New_Client -> next_host = NULL;
        if (localhost -> blocked != NULL) {
            struct host * Temporary_Blocked = localhost -> blocked;
            while (Temporary_Blocked -> next_host != NULL) {
                Temporary_Blocked = Temporary_Blocked -> next_host;
            }
            Temporary_Blocked -> next_host = Block_New_Client;
        } else {
            localhost -> blocked = Block_New_Client;
        }
        Perform_Send_For_Host(server -> fd, Directive);
    } else if (Blocked_Clientt != NULL && Blocked_Clientt_P != NULL && !Is_It_Blocked) {
        struct host * Temporary_Blocked = localhost -> blocked;
        if (strstr(Blocked_Clientt -> ip_addr, Temporary_Blocked -> ip_addr) != NULL) {
            localhost -> blocked = localhost -> blocked -> next_host;
        } else {
            struct host * previous = Temporary_Blocked;
            while (Temporary_Blocked != NULL) {
                if (strstr(Temporary_Blocked -> ip_addr, Blocked_Clientt -> ip_addr) != NULL) {
                    previous -> next_host = Temporary_Blocked -> next_host;
                    break;
                }
                Temporary_Blocked = Temporary_Blocked -> next_host;
            }
        }
        Perform_Send_For_Host(server -> fd, Directive);

    } else {
        if (Is_It_Blocked) {
            cse4589_print_and_log("[BLOCK:ERROR]\n");
            cse4589_print_and_log("[BLOCK:END]\n");
        } else {
            cse4589_print_and_log("[UNBLOCK:ERROR]\n");
            cse4589_print_and_log("[UNBLOCK:END]\n");
        }
    }
}

/** SERVER HANDLE BLOCK OR UNBLOCK REQUEST FROM CLIENTS **/
void Blocking_And_Unblocking_For_Server(char Directive[], int Is_It_Blocked, int File_Des_Client_Request) {
    char IP_Address_For_Client_D[BUFFER_CAPACITY], Port_For_Client_D[BUFFER_CAPACITY];;
    if (Is_It_Blocked) {
        sscanf(Directive, "BLOCK %s %s\n", IP_Address_For_Client_D, Port_For_Client_D);
    } else {
        sscanf(Directive, "UNBLOCK %s %s\n", IP_Address_For_Client_D, Port_For_Client_D);
    }
    struct host * Temporary = clients;
    struct host * Client_Requesting = malloc(sizeof(struct host));
    struct host * Blocked_Clientt = malloc(sizeof(struct host));

    while (Temporary != NULL) {
        if (Temporary -> fd == File_Des_Client_Request) {
            Client_Requesting = Temporary;
        }
        if (strstr(IP_Address_For_Client_D, Temporary -> ip_addr) != NULL) {
            Blocked_Clientt = Temporary;
        }
        Temporary = Temporary -> next_host;
    }

    if (Blocked_Clientt != NULL) {
        if (Is_It_Blocked) {
            struct host * Block_New_Client = malloc(sizeof(struct host));
            memcpy(Block_New_Client -> ip_addr, Blocked_Clientt -> ip_addr, sizeof(Block_New_Client -> ip_addr));
            memcpy(Block_New_Client -> Network_Port_Num, Blocked_Clientt -> Network_Port_Num, sizeof(Block_New_Client -> Network_Port_Num));
            memcpy(Block_New_Client -> hostname, Blocked_Clientt -> hostname, sizeof(Block_New_Client -> hostname));
            Block_New_Client -> fd = Blocked_Clientt -> fd;
            Block_New_Client -> next_host = NULL;
            int Port_New_Blocked_Client = atoi(Block_New_Client -> Network_Port_Num);
            if (Client_Requesting -> blocked == NULL) {
                Client_Requesting -> blocked = malloc(sizeof(struct host));
                Client_Requesting -> blocked = Block_New_Client;
            } else if (Port_New_Blocked_Client < atoi(Client_Requesting -> blocked -> Network_Port_Num)) {
                Block_New_Client -> next_host = Client_Requesting -> blocked;
                Client_Requesting -> blocked = Block_New_Client;
            } else {
                struct host * Temporary = Client_Requesting -> blocked;
                while (Temporary -> next_host != NULL && atoi(Temporary -> next_host -> Network_Port_Num) < Port_New_Blocked_Client) {
                    Temporary = Temporary -> next_host;
                }
                Block_New_Client -> next_host = Temporary -> next_host;
                Temporary -> next_host = Block_New_Client;
            }

            Perform_Send_For_Host(File_Des_Client_Request, "SUCCESSBLOCK\n");
        } else {
            struct host * Temporary_Blocked = Client_Requesting -> blocked;
            if (strstr(Temporary_Blocked -> ip_addr, Blocked_Clientt -> ip_addr) != NULL) {
                Client_Requesting -> blocked = Client_Requesting -> blocked -> next_host;
            } else {
                struct host * previous = Temporary_Blocked;
                while (Temporary_Blocked != NULL) {
                    if (strstr(Temporary_Blocked -> ip_addr, Blocked_Clientt -> ip_addr) != NULL) {
                        previous -> next_host = Temporary_Blocked -> next_host;
                        break;
                    }
                    Temporary_Blocked = Temporary_Blocked -> next_host;
                }
            }
            Perform_Send_For_Host(File_Des_Client_Request, "SUCCESSUNBLOCK\n");
        }
    } else {
        if (Is_It_Blocked) {
            Perform_Send_For_Host(File_Des_Client_Request, "ERRORBLOCK\n");
        } else {
            Perform_Send_For_Host(File_Des_Client_Request, "ERRORUNBLOCK\n");
        }
    }
}

/***  PRINT BLOCKED ***/
void Print_Blocked_For_Server(char Blockers_IP_Address[]) {
    struct host * Temporary = clients;
    while (Temporary != NULL) {
        if (strstr(Blockers_IP_Address, Temporary -> ip_addr) != NULL) {
            break;
        }
        Temporary = Temporary -> next_host;
    }
    if (Check_Valid_IP_Host(Blockers_IP_Address) && Temporary) {
        cse4589_print_and_log("[BLOCKED:SUCCESS]\n");
        struct host * Temporary_Blocked = clients;
        Temporary_Blocked = Temporary -> blocked;
        int Identity = 1;
        while (Temporary_Blocked != NULL) {
            cse4589_print_and_log("%-5d%-35s%-20s%-8d\n", Identity, Temporary_Blocked -> hostname, Temporary_Blocked -> ip_addr, atoi(Temporary_Blocked -> Network_Port_Num));
            Identity = Identity + 1;
            Temporary_Blocked = Temporary_Blocked -> next_host;
        }
    } else {
        cse4589_print_and_log("[BLOCKED:ERROR]\n");
    }

    cse4589_print_and_log("[BLOCKED:END]\n");
}

/** SERVER HANDLE LOGOUT REQUEST FROM CLIENT **/
void Logout_Handler_For_Server(int File_Des_Client_Request) {
    struct host * Temporary = clients;
    while (Temporary != NULL) {
        if (Temporary -> fd == File_Des_Client_Request) {
            Perform_Send_For_Host(File_Des_Client_Request, "SUCCESSLOGOUT\n");
            Temporary -> IsUserLoggedIn = 0;
            break;
        }
        Temporary = Temporary -> next_host;
    }
    if (Temporary == NULL) {
        Perform_Send_For_Host(File_Des_Client_Request, "ERRORLOGOUT\n");
    }
}

/** CLIENT EXIT **/
void Exit_Handler_For_Client() {
    Perform_Send_For_Host(server -> fd, "EXIT");
    cse4589_print_and_log("[EXIT:SUCCESS]\n");
    cse4589_print_and_log("[EXIT:END]\n");
    exit(0);
}

/** SERVER HANDLE EXIT REQUEST FROM CLIENT **/
void Exit_Handler_For_Server(int File_Des_Client_Request) {
    struct host * Temporary = clients;
    if (Temporary -> fd == File_Des_Client_Request) {
        clients = clients -> next_host;
    } else {
        struct host * previous = Temporary;
        while (Temporary != NULL) {
            if (Temporary -> fd == File_Des_Client_Request) {
                previous -> next_host = Temporary -> next_host;
                Temporary = Temporary -> next_host;
                break;
            }
            Temporary = Temporary -> next_host;
        }
    }
}

/**
 * main function
 *
 * @param  argc Number of arguments
 * @param  argv The argument list
 * @return 0 EXIT_SUCCESS
 */
int main(int argc, char **argv) {
    /*Init. Logger*/
    cse4589_init_log(argv[2]);

    /*Clear LOGFILE*/
    fclose(fopen(LOGFILE, "w"));

    /*Start Here*/

    if (argc != 3) {
        exit(EXIT_FAILURE);
    }

    // initialise the host
    Initialize_Host(strcmp(argv[1], "s") == 0, argv[2]);

    return 0;
}