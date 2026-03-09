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
#define BUFFER_SIZE 1024
#define MAX_LINE_LENGTH 256
#define ERROR 1
#define LLDPD_STATUS_ON 1
#define LLDPD_STATUS_OFF 0

int lldpd_status = 0;


int check_lldpd_status(struct vty    *vty)
{

	FILE * pf;
	char buffer[BUFFER_SIZE];

	system("rm /tmp/lldpd_ps.tmp -rf");
	system("ps aux | grep lldpd > /tmp/lldpd_ps.tmp");

	pf = fopen("/tmp/lldpd_ps.tmp", "r");

	if (!pf) {
		vty_out (vty, "  Unable to open file. %s", VTY_NEWLINE);
		vty_out (vty, "  Please check whether file exists and you have read privilege.%s", VTY_NEWLINE);
		exit(EXIT_FAILURE);
	}

	fread(buffer, BUFFER_SIZE, 1, pf);
	if(strstr(buffer, "/usr/bin/lldpd") || strstr(buffer, "root     lldpd")){
		fclose(pf);
		return  LLDPD_STATUS_ON;
	}else {
		fclose(pf);
		return  LLDPD_STATUS_OFF;
	}

}



int lldpd_config_write(struct vty    *vty)
{
	vty_out(vty,"!%s",VTY_NEWLINE);
	vty_out(vty,"![Lldpd]%s",VTY_NEWLINE);
	if(lldpd_status == 1)
		vty_out(vty, "lldpd enable %s", VTY_NEWLINE);
	vty_out(vty,"!%s",VTY_NEWLINE);
	vty_out(vty,"%s",VTY_NEWLINE);
	return CMD_SUCCESS;

}

DEFUN(vty_lldpd_mode_set,
        vty_lldpd_mode_set_cmd,
        "lldpd enable",
        CMD_LLDPD_CONFIG_STR
	CMD_CLOCK_MODE)
{

	if(check_lldpd_status(vty)){
		vty_out (vty, "  lldpd process already exists!. %s", VTY_NEWLINE);
	} else {
		system("lldpd -d &");
		if(!check_lldpd_status(vty)){
			vty_out (vty, "The LLDPD process is not enabled!. %s", VTY_NEWLINE);
			return ERROR;
		}
		lldpd_status = LLDPD_STATUS_ON;
	}
	return CMD_SUCCESS;
}

DEFUN(show_vty_lldpd,
        show_vty_lldpd_cmd,
        "show lldpd (chassis|neighbor)",
        CMD_LLDPD_CONFIG_STR)
{
    char buffer[BUFFER_SIZE];
    int totalRead = 0;
    size_t buffer_size = BUFFER_SIZE;

    if(!check_lldpd_status(vty)){
        vty_out (vty, "The LLDPD process is not enabled. Please enable it first!. %s", VTY_NEWLINE);
        return  ERROR;
    }

    system("rm /tmp/lldpdchassis.tmp -rf");
    if(!strcmp("chassis",argv[0]))
        system("lldpcli show chassis  >/tmp/lldpdchassis.tmp");
    else
        system("lldpcli show neighbor  >/tmp/lldpdchassis.tmp");
    FILE *file = fopen("/tmp/lldpdchassis.tmp", "r");

    // Read and print the file's contents
    if (file == NULL) {
        perror("Error opening file");
        return 1;
    }
    while(fgets(buffer, BUFFER_SIZE, file) != NULL)                     /* Repeat this until read line is not NULL */
    {
        totalRead = strlen(buffer);                                 /* Total character read count */
        buffer[totalRead - 1] = buffer[totalRead - 1] == '\n'       /* Trim new line character from last if exists. */
            ? '\0'
            : buffer[totalRead - 1];
        vty_out (vty, "  %s %s",buffer, VTY_NEWLINE);
    }
    fclose(file);
    return CMD_SUCCESS;
}

DEFUN(no_vty_lldpd,
        vty_lldpd_disable_set_cmd,
        "lldpd disable",
        CMD_LLDPD_CONFIG_STR)
{
    if(check_lldpd_status(vty)){
        system("killall lldpd");
        lldpd_status = LLDPD_STATUS_OFF;
    }else {
        vty_out (vty, "  lldpd process does not exists!. %s", VTY_NEWLINE);
    }
    return CMD_SUCCESS;
}
DEFUN (vty_show_lldpd_status,
        show_vty_lldpd_status_cmd,
        "show lldpd status",
        CMD_SHOW
        CMD_LLDPD_CONFIG_PROMPT)
{
    vty_out (vty, "-------------------------------------------------------------%s", VTY_NEWLINE);
    if(check_lldpd_status(vty)){
        vty_out (vty, "LLDPD status : enable %s", VTY_NEWLINE);
    } else {
        vty_out (vty, "LLDPD status : disable %s", VTY_NEWLINE);
    }
    vty_out (vty, "-------------------------------------------------------------%s", VTY_NEWLINE);
    return CMD_SUCCESS;
}
DEFUN (vty_lldpd_show_running_config_all,
        vty_lldpd_show_running_config_all_cmd,
        "show running-config lldpd",
        CMD_SHOW
        CMD_RUNNING_CONFIG_PROMPT
        CMD_LLDPD_CONFIG_PROMPT)
{
	lldpd_config_write(vty);
	return CMD_SUCCESS;
}

void switch_lldpd_vty_init()
{
	install_element (CONFIG_NODE, &vty_lldpd_mode_set_cmd);
	install_element (CONFIG_NODE, &vty_lldpd_disable_set_cmd);
	install_element (CONFIG_NODE, &show_vty_lldpd_cmd);
	install_element (CONFIG_NODE, &show_vty_lldpd_status_cmd);
	install_element (CONFIG_NODE, &vty_lldpd_show_running_config_all_cmd);
}
