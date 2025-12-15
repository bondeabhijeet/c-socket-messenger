//
// Created by abhinnam and abonde on 3/19/25.
//
#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <netdb.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>

#include "../include/global.h"
#include "../include/logger.h"
#include "../include/services.h"

/*** GET IP4 OR IP6 ADDRESS***/
void *Get_Addr_In_For_Host(struct sockaddr *sa)
{
    if (sa->sa_family == AF_INET)
    {
        return &(((struct sockaddr_in *)sa)->sin_addr);
    }
    return &(((struct sockaddr_in6 *)sa)->sin6_addr);
}

/*** CHECK VALID IP4 ADDRESS***/
int Check_Valid_IP_Host(char ip_addr[BUFFER_CAPACITY])
{
    struct sockaddr_in sa;
    int result = inet_pton(AF_INET, ip_addr, &(sa.sin_addr));
    return result != 0;
}

/***  GET HOSTNAME AND IP4 ADDRESS OF LOCAL SYSTEM
      NOTE: The following function has been inspired from
      https://www.geeksforgeeks.org/c-program-display-hostname-ip-address/
***/
void Set_Hostname_IP_For_Host(struct host *h)
{
    char Buffer_For_Host[BUFFER_CAPACITY];
    struct hostent *Host_ENTRY;
    int hostname;

    // To retrieve hostname
    hostname = gethostname(Buffer_For_Host, sizeof(Buffer_For_Host));
    // To retrieve host information
    Host_ENTRY = gethostbyname(Buffer_For_Host);
    memcpy(h->ip_addr, inet_ntoa(*((struct in_addr *)Host_ENTRY->h_addr_list[0])), sizeof(h->ip_addr));
    memcpy(h->hostname, Buffer_For_Host, sizeof(h->hostname));
    return;
}

/** SEND A MESSAGE TO FROM LOCALHOST TO REMOTEHOST (CAN BE BACKGROUND MSG OR COMMAND) **/
void Perform_Send_For_Host(int fd, char msg[])
{
    int rv;
    rv = send(fd, msg, strlen(msg) + 1, 0);
}


/***  AUTHOR COMMAND ***/
void Print_For_Author_Host() {
    cse4589_print_and_log("[AUTHOR:SUCCESS]\n");
    cse4589_print_and_log("I, Abhinna, have read and understood the course academic integrity policy.\n");
    cse4589_print_and_log("I, Abhijeet, have read and understood the course academic integrity policy.\n");
    cse4589_print_and_log("[AUTHOR:END]\n");
}


/**  IP Command
 * @param h: host
**/
void Print_IP_For_Host(struct host *h) {
    cse4589_print_and_log("[IP:SUCCESS]\n");
    cse4589_print_and_log("IP:%s\n", h -> ip_addr);
    cse4589_print_and_log("[IP:END]\n");
}

/** PORT Commnd 
 * @param h: host
**/

void Print_Port_For_Host(struct host *h) {
    cse4589_print_and_log("[PORT:SUCCESS]\n");
    cse4589_print_and_log("PORT:%s\n", h -> Network_Port_Num);
    cse4589_print_and_log("[PORT:END]\n");
}