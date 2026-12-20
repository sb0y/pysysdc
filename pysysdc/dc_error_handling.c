#include <errno.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "dc_error_handling.h"

#define STRERR_SIZE 256

/*
 * Per-thread error state: calls run with the GIL released, so several threads can fail at once.
 * A shared state mixed their messages and raced on free(sd_error).
 */
static __thread enum dc_error_codes_t dc_error_code = DC_NO_ERROR;
static __thread char *sd_error = NULL;

static inline const char *enum_to_str(enum dc_error_codes_t err)
{
	static const char *strings[] = 
	{
		[DC_NO_ERROR] = "",
		[BUS_VALUE_IS_NULL] = "bus value is NULL",
		[FUNC_ARG_IS_NULL] = "func arg is NULL",
		[FAILED_TO_PARSE_REPLY] = "Failed to parse response message",
		[FAILED_TO_CONNECT_TO_SYSTEM_BUS] = "Failed to connect to system bus",
		[FAILED_TO_GET_PROPERTY] = "Failed to get property",
		[USER_DATA_IS_NULL] = "User data is null",
		[FAILED_TO_PARSE_PARAMETERS] = "Failed to parse parameters",
		[FAILED_TO_PROCESS_BUS] = "Failed to process bus",
		[FAILED_TO_WAIT_BUS] = "Failed to wait bus",
		[FAILED_TO_ISSUE_METHOD_CALL] = "Failed to issue method call",
		[FAILED_TO_ACQUIRE_SERVICE_NAME] = "Failed to acquire service name",
		[FAILED_TO_CALL_METHOD] = "Failed to call method",
		[FAILED_TO_ADD_OBJECT_VTABLE] = "Failed to add object vtable",
		[FAILED_TO_REPLY_METHOD_RETURN] = "Failed to reply method return",
		[FAILED_TO_RUN_PYTHON_FUNCTION] = "Failed to run python function",
		[FAILED_TO_GET_SD_FD] = "Failed to get bus file descriptor",
		[FAILED_EPOLL_CREATE] = "Failed to call epoll_create()",
		[FAILED_EPOLL_CTL] = "Failed to call epoll_ctl()"
	};

	return strings[err];
}

void set_dc_error(enum dc_error_codes_t err)
{
	dc_error_code = err;
	/* a new error without a message: a message left from an earlier error does not belong to it */
	if(sd_error)
	{
		free(sd_error);
		sd_error = NULL;
	}
}

void set_dc_error_msg(enum dc_error_codes_t er_code, const char *err)
{
	dc_error_code = er_code;
	if(sd_error)
		free(sd_error);
	/* err is sd_bus_error.message, which may be NULL (e.g. a local error on older systemd) */
	sd_error = err ? strdup(err) : NULL;
}

char* get_last_error(int code)
{
	char *buf = NULL;
	char strerr_buf[STRERR_SIZE] = { 0 };
	const char *dc_err_str = enum_to_str(dc_error_code);
	size_t buf_size = 0;

	strerror_r(-code, strerr_buf, sizeof(strerr_buf));

	buf_size = strlen(dc_err_str) + (sd_error ? strlen(sd_error) : 0) + strlen(strerr_buf) + 8;
	buf = (char*) malloc(buf_size);
	if(buf)
	{
		if(sd_error == NULL)
			snprintf(buf, buf_size, "%s, %s", dc_err_str, strerr_buf);
		else
			snprintf(buf, buf_size, "%s, %s, %s", dc_err_str, sd_error, strerr_buf);
	}

	dc_clean_error();

	return buf;
}

int dc_has_error(void)
{
	return dc_error_code != DC_NO_ERROR;
}

void dc_clean_error(void)
{
	dc_error_code = DC_NO_ERROR;
	// python GC free?
	if(sd_error)
	{
		free(sd_error);
		sd_error = NULL;
	}
}

void dc_error_init(void)
{
	//dc_errors = realloc(dc_errors, ++Naccounts * sizeof(*tmp))
}