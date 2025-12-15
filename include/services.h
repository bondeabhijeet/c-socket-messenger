#include "global.h"
#ifndef COMMANDS_H_
#define COMMANDS_H_

// HELPER FUNCTIONS
void *Get_Addr_In_For_Host(struct sockaddr *sa);
int Check_Valid_IP_Host(char ip_addr[BUFFER_CAPACITY]);
void Set_Hostname_IP_For_Host(struct host *h);
void Perform_Send_For_Host(int fd, char msg[]);


// AUTHOR
void Print_For_Author_Host();

// IP
void Print_IP_For_Host(struct host *h);

// PORT
void Print_Port_For_Host(struct host *h);


#endif