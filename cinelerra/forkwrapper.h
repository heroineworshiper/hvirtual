/*
 * CINELERRA
 * Copyright (C) 2009-2024 Adam Williams <broadcast at earthling dot net>
 * 
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 * 
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 * 
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 * 
 */

#ifndef FORKWRAPPER_H
#define FORKWRAPPER_H

// Utility functions for all the forking classes


#include "mutex.inc"
#include <stdint.h>
#include <arpa/inet.h>

// special command codes
#define EXIT_CODE 0x7ffffffe
#define FORWARD_COMMAND 0x7fffffff
// read a result code from a tunnel without running a command
#define READ_RESULT 0x7ffffffd

// special result codes
#define READ_RESULT_FAILED ((int64_t)-0x8000000000000000)
#define RESULT_UNDEFINED ((int64_t)-0x7fffffffffffffff)


class ForkWrapper;


class ForkWrapper
{
public:
	ForkWrapper();
	virtual ~ForkWrapper();

// title for debugging
    void set_title(const char *title);

// Can't start in the constructor because it'll erase the subclass constructor.
// parent_fork = use the parent_fd in the provided object instead of creating
// a new one.
	void start(ForkWrapper *parent_fork);

// connect this FileFork to a parent_fd in another FileFork started 
// with parent_fork set
    void setup_dummy(ForkWrapper *parent_fork, int pid);
// runs on the parent process to accept the connectiong from the child
    void connect_child_fd();

// Called by subclass to send a command to exit the loop
// TODO: needs to support tunneling from a dummy
	void stop();
// run commands in the child
	void child_loop();
	virtual void init_child();
	virtual int handle_command();
// return 1 if the child is running.  Requires pid to be set in the dummy.
	int child_running();
// Return -1 if the fd is dead or 0 on success
	int read_timeout(int fd, unsigned char *data, int size);

// Called by parent to send commands
	int send_command(int token, 
		unsigned char *data,
		int bytes);

// Called by child to get commands
	int read_command(int use_timeout);
// Called by parent to read a result code
	int64_t read_result();

// read a result from a daisychained process
    int64_t read_result(ForkWrapper *src);

// Called by child to send result
	int send_result(int64_t value, unsigned char *data, int data_size);

	int done;
	int pid;
// don't rejoin with the pid if this is set
    int is_dummy;


// if this ForkWrapper is a dummy pointing to a real filefork in a different
// memory space
// pointer in the parent_fd's object
    ForkWrapper *parent_fork;
// address of the parent filefork
    struct sockaddr_in parent_addr;

// undefined on the parent
// updated by read_command on the child
	int command_token;
	unsigned char *command_data;
	int command_bytes;
	int command_allocated;


    int64_t result_value;
	unsigned char *result_data;
	int result_bytes;
	int result_allocated;
// Only allow 1 send_command + read_result at a time
	Mutex *lock;
    const char *title;

private:
// the fd we accept connections on
	int parent_fd;
// the fd we communicate on
	int child_fd;
};



#endif



