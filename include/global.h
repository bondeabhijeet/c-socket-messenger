#ifndef GLOBAL_H_
#define GLOBAL_H_

#define HOSTNAME_LEN 128
#define PATH_LEN 256

#define BUFFER_CAPACITY 500
#define BUFFER_CAPACITY_MAXIMUM_B 500 * 200
#define STDIN 0

struct host {
    char hostname[BUFFER_CAPACITY];
    char ip_addr[BUFFER_CAPACITY];
    char Network_Port_Num[BUFFER_CAPACITY];
    int MessageCountSent;
    int MessageCountReceived;
    char status[BUFFER_CAPACITY];
    int fd;
    struct host *blocked;
    struct host *next_host;
    int IsUserLoggedIn;
    int IsMainServer;
    struct Message *PendingMessages;
};


struct Message {
    char text[BUFFER_CAPACITY_MAXIMUM_B];
    struct host *ReceivedFromClient;
    struct Message *next_message;
    int is_broadcast;
};


// APPLICATION STARTUP
void Initialize_Host(int IsMainServer, char *port);
void Initialize_Server();
void Initialize_Client();

// COMMAND EXECUTION
void Perform_Command(char Directive[], int File_Des_Client_Request);
void Perform_Command_For_Host(char Directive[], int File_Des_Client_Request);
void Perform_Command_For_Server(char Directive[], int File_Des_Client_Request);
void Perform_Command_For_Client(char Directive[]);

// _LIST
void Print_Client_List_For_Clients();

// LOGIN
int Connect_Client_To_Server(char IP_Of_Server[], char PORT_Of_Server[]);
void Login_For_Client(char IP_Of_Server[], char PORT_Of_Server[]);
void Handler_For_Server_Login(char IP_Address_For_Client_D[], char Port_For_Client_D[], char Hostname_For_Client_D[], int File_Des_Client_Request);

// REFRESH
void Refresh_List_For_Client(char String_Of_List_Client[]);
void Refresh_List_For_Server(int File_Des_Client_Request);

// SEND
void Send_Handler_For_Server(char IP_Address_For_Client_D[], char msg[], int File_Des_Client_Request);
void Send_For_Client(char Directive[]);
void Receive_Handler_For_Client(char IP_Address_For_Client_D[], char msg[]);

// BROADCAST
void Broadcast_Handler_For_Server(char msg[], int File_Des_Client_Request);

// BLOCK AND UNBLOCK
void Blocking_And_Unblocking_For_Client(char Directive[], int Is_It_Blocked);
void Blocking_And_Unblocking_For_Server(char Directive[], int Is_It_Blocked, int File_Des_Client_Request);

// BLOCKED
void Print_Blocked_For_Server(char Blockers_IP_Address[]);

// LOGOUT
void Logout_Handler_For_Server(int File_Des_Client_Request);

// EXIT
void Exit_Handler_For_Server(int File_Des_Client_Request);
void Exit_Handler_For_Client();

// STATISTICS
void Print_Statistics_For_Server();

#endif
