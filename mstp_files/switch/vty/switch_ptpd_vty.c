/*
	Create by Narashimhareddy at 20231211
*/
#include <zebra.h>
#include <command.h>
#include <global.h>

#include <app_types.h>
#include <cmd_help.h>
#include <switch_err.h>
#include <vty_switch_err.h>

#include <ts_cli_parsing.h>
#include <utility.h>
#include <switch_cmd.h>
#define BUFFER_SIZE 128
#define MAX_LINE_LENGTH 256
#define ERROR 1

void *executeCommand(void *arg) {
	char *ptpdstr = (char *)arg;
	system(ptpdstr);
	pthread_exit(NULL);
}

DEFUN(vty_ptpd_mode_set,
        vty_ptpd_mode_set_cmd,
        "ptpd clock mode (masterslave | masteronly| hybrid ) interface "CMD_INTERFACE_NAME"",
        CMD_PTPD_CONFIG_STR
        CMD_CLOCK_MODE)
{
	char line[MAX_LINE_LENGTH];
	char tmp[16];
	char ptpdstr[128];
	FILE * pf;
	int rv = CMD_SUCCESS;
	char buffer[BUFFER_SIZE];
	pthread_t tid;
	int rv_thread;
	const char *searchString = "PTPDv2 startup failed";
	const char *filename = "/tmp/ptpdoutput.tmp";

	system("rm /tmp/ptpd_ps.tmp -rf");
	system("ps | grep ptpd2 > /tmp/ptpd_ps.tmp");
	pf = fopen("/tmp/ptpd_ps.tmp", "r");
	if (!pf) {
		vty_out (vty, "  Unable to open file. %s", VTY_NEWLINE);
		vty_out (vty, "  Please check whether file exists and you have read privilege.%s", VTY_NEWLINE);
		exit(EXIT_FAILURE);
	}
	fread(buffer, BUFFER_SIZE, 1, pf);
	if(strstr(buffer, "/usr/bin/ptpd2") || strstr(buffer, "root     ptpd2")){
		vty_out (vty, "  ptpd2 process already exists!. %s", VTY_NEWLINE);
		fclose(pf);
		return  ERROR;
	}
	fclose(pf);
	strcpy(tmp,argv[1]);
	if(!strcmp("masterslave", argv[0])) {
		sprintf(ptpdstr,"ptpd2 -C -m -i %s > /tmp/ptpdoutput.tmp 2>&1",tmp);
	} else if(!strcmp("masteronly", argv[0])) {
		sprintf(ptpdstr,"ptpd2 -C -M -i %s > /tmp/ptpdoutput.tmp 2>&1",tmp);
	} else {
		sprintf(ptpdstr,"ptpd2 -C -y -i %s > /tmp/ptpdoutput.tmp 2>&1",tmp);
	}
	rv_thread = pthread_create(&tid, NULL, executeCommand, (void *)ptpdstr);
	if (rv_thread != 0) {
		vty_out (vty, "  PTPDv2 startup failed. %s", VTY_NEWLINE);
		exit(EXIT_FAILURE);
	}
	rv_thread = pthread_detach(tid);
	if (rv_thread != 0) {
		printf("Error: pthread_detach failed\n");
		exit(EXIT_FAILURE);
	}
	sleep(3);
	// Open the file
	if (access(filename, F_OK) != -1) {
		pf = fopen(filename, "r");
		if (pf == NULL) {
			vty_out (vty, "  Unable to open file. %s", VTY_NEWLINE);
			vty_out (vty, "  Please check whether file exists and you have read privilege.%s", VTY_NEWLINE);
			exit(EXIT_FAILURE);

		}
	} else { 
		vty_out (vty, "  ptpd2 process does not exists!. %s", VTY_NEWLINE);
		return  ERROR;
	}

	// Read each line of the file
	while (fgets(line, sizeof(line), pf)) {
		// Check if the line contains the search string
		if (strstr(line, searchString) != NULL) {
			vty_out (vty, "  PTP current  state :- %s %s",searchString,VTY_NEWLINE);
			break; // Stop reading the file after finding the interface name and content within quotes
		}
	}
	fclose(pf);
	return CMD_SUCCESS;
}

DEFUN(show_vty_ptpd,
        show_vty_ptpd_cmd,
        "show ptpd brief",
        CMD_PTPD_CONFIG_STR)
{
	FILE *file;
	char line[MAX_LINE_LENGTH];
	const char *searchString = "PTPDv2 started successfully on";
	const char *searchString_ms = "masterslave";
	const char *searchString_mo = "masteronly";
	const char *searchString_so = "slaveonly";
	const char *searchString_hy = "hybrid";
	const char *searchString_con = "Configuration OK";
	const char *searchString_st = "(mst) Now in state:";
	const char *searchString_init = "(lstn_init) Now in state:";
	const char *filename = "/tmp/ptpdoutput.tmp";

	// Open the file
	if (access(filename, F_OK) != -1) {
		file = fopen(filename, "r");
		if (file == NULL) {
			vty_out (vty, "  Unable to open file. %s", VTY_NEWLINE);
			vty_out (vty, "  Please check whether file exists and you have read privilege.%s", VTY_NEWLINE);
			exit(EXIT_FAILURE);
		}
	} else {
		vty_out (vty, "  ptpd2 process does not exists!. %s", VTY_NEWLINE);
		return  ERROR;
	}

	// Read each line of the file
	while (fgets(line, sizeof(line), file)) {
		// Check if the line contains the search string
		if (strstr(line, searchString_con) != NULL)
			vty_out (vty, "  configurion state : OK %s",VTY_NEWLINE);
		if (strstr(line, searchString_hy) != NULL)
			vty_out (vty, "  ptpengine:log_delayreq_interval : %s %s",searchString_hy,VTY_NEWLINE);
		if (strstr(line, searchString_ms) != NULL)
			vty_out (vty, "  clock mode :        %s %s",searchString_ms,VTY_NEWLINE);
		else if (strstr(line, searchString_so) != NULL)
			vty_out (vty, "  clock mode :        %s %s",searchString_ms,VTY_NEWLINE);
		else if (strstr(line, searchString_mo) != NULL)
			vty_out (vty, "  clock mode :        %s %s",searchString_ms,VTY_NEWLINE);

		if (strstr(line, searchString) != NULL) {
			char *interfaceName = strstr(line, searchString) + strlen(searchString) + 1;
			char *nextSpace = strchr(interfaceName, ' ');
			// Extract the first word (interface name)
			if (nextSpace != NULL) {
				*nextSpace = '\0';
				vty_out (vty, "  Interface name :    %s %s",interfaceName,VTY_NEWLINE);
			}
		}
		if (strstr(line, searchString_init) != NULL) {
			char *interfaceName = strstr(line, searchString_init) + strlen(searchString_init) + 1;
			char *nextSpace = strchr(interfaceName, '\n');

			// Extract the first word (interface name)
			if (nextSpace != NULL) {
				*nextSpace = '\0';
				vty_out (vty, "  PTP previous state: %s %s",interfaceName,VTY_NEWLINE);
			}
		}

		if (strstr(line, searchString_st) != NULL) {
			char *interfaceName = strstr(line, searchString_st) + strlen(searchString_st) + 1;
			char *nextSpace = strchr(interfaceName, ' ');

			// Extract the first word (interface name)
			if (nextSpace != NULL) {
				*nextSpace = '\0';
				vty_out (vty, "  PTP current state : %s %s",interfaceName,VTY_NEWLINE);
			}



			break; // Stop reading the file after finding the interface name and content within quotes
		}
	}
	// Close the file
	fclose(file);
	return CMD_SUCCESS;
}

DEFUN(no_vty_ptpd,
        vty_ptpd_disable_set_cmd,
        "no ptpd",
        CMD_PTPD_CONFIG_STR)
{
	FILE * pf;
	char buffer[BUFFER_SIZE];

	system("rm /tmp/ptpd_ps.tmp -rf");
	system("ps | grep ptpd2 > /tmp/ptpd_ps.tmp");
	pf = fopen("/tmp/ptpd_ps.tmp", "r");
	if (!pf) {
		vty_out (vty, "  Unable to open file. %s", VTY_NEWLINE);
		vty_out (vty, "  Please check whether file exists and you have read privilege.%s", VTY_NEWLINE);
		exit(EXIT_FAILURE);
	}
	fread(buffer, BUFFER_SIZE, 1, pf);
	if(strstr(buffer, "/usr/bin/ptpd2") || strstr(buffer, "root     ptpd2")){
		system("killall ptpd2");
		system("rm /tmp/ptpdoutput.tmp -rf");
	} else {
		vty_out (vty, "  ptpd2 process does not exists!. %s", VTY_NEWLINE);
	}
	return CMD_SUCCESS;
}

void switch_ptpd_vty_init()
{
	install_element (CONFIG_NODE, &vty_ptpd_mode_set_cmd);
	install_element (CONFIG_NODE, &vty_ptpd_disable_set_cmd);
	install_element (CONFIG_NODE, &show_vty_ptpd_cmd);
}
