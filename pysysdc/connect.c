//#include <stdio.h>
//#include <pthread.h>
//#include <stdlib.h>
//#include <sys/types.h>
//#include <unistd.h>
//#include <sys/syscall.h>
#include "connect.h"
#include "dc_error_handling.h"

#include <pthread.h>

static sd_bus *g_client_bus = NULL;
static sd_bus *g_server_bus = NULL;

/*
 * sd_bus is not thread-safe, and all Python threads of a process share g_client_bus
 * (calls run with the GIL released). Every client-bus operation, including closing it,
 * runs under this mutex. Take it only after releasing the GIL, never the other way round.
 */
static pthread_mutex_t g_client_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_once_t g_atfork_once = PTHREAD_ONCE_INIT;

/*
 * In the child after fork():
 *  - the mutex may have been held by another thread of the parent, which does not exist here,
 *    so it would stay locked forever: re-initialize it;
 *  - the inherited client bus belongs to the parent and sd-bus refuses to use it (-ECHILD):
 *    forget it, so the next call opens the child's own connection. It is not unref'd on purpose:
 *    sd-bus objects of the parent must not be touched in the child.
 */
static void client_mutex_atfork_child(void)
{
	pthread_mutex_init(&g_client_mutex, NULL);
	g_client_bus = NULL;
}

static void client_mutex_register_atfork(void)
{
	pthread_atfork(NULL, NULL, client_mutex_atfork_child);
}

void client_bus_lock(void)
{
	pthread_once(&g_atfork_once, client_mutex_register_atfork);
	pthread_mutex_lock(&g_client_mutex);
}

void client_bus_unlock(void)
{
	pthread_mutex_unlock(&g_client_mutex);
}

sd_bus* get_server_bus(void)
{
	return g_server_bus;
}

sd_bus* get_client_bus(void)
{
	return g_client_bus;
}

int is_server_bus_open(void)
{
	if(g_server_bus)
		return 1;

	return 0;
}

int is_client_bus_open(void)
{
	if(g_client_bus)
		return 1;

	return 0;
}

sd_bus* acquire_server_bus(void)
{
	if(!g_server_bus)
	{
		server_bus_open();
	}
	return g_server_bus;
}

sd_bus* acquire_client_bus(void)
{
	if(!g_client_bus)
	{
		client_bus_open();
	}
	return g_client_bus;
}

sd_bus* bus_open()
{
	//pthread_mutex_lock(&mutex);
		sd_bus *bus = NULL;
		int r = sd_bus_open_system(&bus);
		if (r < 0) {
			set_dc_error(FAILED_TO_CONNECT_TO_SYSTEM_BUS);
			bus = NULL;
		}

	//	fprintf(stderr, "new bus connection: %p\n", g_bus);
	//pthread_mutex_unlock(&mutex);

	return bus;
}

sd_bus* client_bus_open(void)
{
	g_client_bus = bus_open();
	if (dc_has_error())
	{
		return NULL;
	}

	return g_client_bus;
}

sd_bus* server_bus_open(void)
{
	g_server_bus = bus_open();
	if (dc_has_error())
	{
		return NULL;
	}

	return g_server_bus;
}

void client_bus_close(void)
{
	if(g_client_bus)
	{
		bus_close(&g_client_bus);
		g_client_bus = NULL;
	}
}

void server_bus_close(void)
{
	if(g_server_bus)
	{
		bus_close(&g_server_bus);
		g_server_bus = NULL;
	}
}

void bus_close(sd_bus **bus)
{
	//pthread_mutex_lock(&mutex);
		//pid_t x = syscall(__NR_gettid);
		//fprintf(stderr, "unref %d\n", x);
		if(bus && *bus)
		{
			sd_bus_flush_close_unref(*bus);
			*bus = NULL;
		}
	//pthread_mutex_unlock(&mutex);
}

void server_bus_deinit(void)
{
	server_bus_close();
}

void client_bus_deinit(void)
{
	//fprintf(stdout, "CLIENT DEINIT\n");
	client_bus_close();
}