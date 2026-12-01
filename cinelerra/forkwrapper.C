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



#include "bcsignals.h"
#include "bcwindowbase.inc"
#include "forkwrapper.h"
#include "mutex.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <unistd.h>
#include <netinet/tcp.h>





ForkWrapper::ForkWrapper()
{
	done = 0;
	command_data = 0;
	command_allocated = 0;
    result_value = RESULT_UNDEFINED;
	result_data = 0;
	result_allocated = 0;
	parent_fd = -1;
	child_fd = -1;
	pid = 0;
    is_dummy = 0;
	parent_fork = 0;
    lock = new Mutex("ForkWrapper::lock");
    title = "";
//printf("ForkWrapper::ForkWrapper %d this=%p\n", 
//__LINE__, this);
}

ForkWrapper::~ForkWrapper()
{
	int status;

//printf("ForkWrapper::~ForkWrapper %d this=%p parent_fd=%d child_fd=%d\n", 
//__LINE__, (ForkWrapper*)this, parent_fd, child_fd);
	if(parent_fd >= 0) 
    {
        close(parent_fd);
        parent_fd = -1;
    }

	if(child_fd >= 0)
    {
        close(child_fd);
        child_fd = -1;
    }

	if(!is_dummy && pid) 
	{
		waitpid(pid, &status, 0);
	}

	delete [] command_data;
	delete lock;
}

void ForkWrapper::set_title(const char *title)
{
    this->title = title;
}

void ForkWrapper::start(ForkWrapper *parent_fork)
{
//printf("ForkWrapper::start %d this=%p parent_fork=%p\n", 
//__LINE__, this, parent_fork);
    this->parent_fork = parent_fork;

// create the server socket which the child connects to
    if(!parent_fork)
    {
        int flag = 1;
        socklen_t addrlen = sizeof(parent_addr);
        bzero(&parent_addr, addrlen);
        parent_fd = socket(AF_INET, SOCK_STREAM, 0);
        setsockopt(parent_fd, IPPROTO_TCP, TCP_NODELAY, (char *)&flag, sizeof(int));

// Bind to any available interface
        parent_addr.sin_addr.s_addr = htonl(INADDR_ANY);
 // Let the OS choose an ephemeral port
        parent_addr.sin_port = 0;
        if (bind(parent_fd, (struct sockaddr *)&parent_addr, addrlen) < 0) {
            printf("ForkWrapper::start %d: bind failed %s\n", 
                __LINE__, 
                strerror(errno));
            close(parent_fd);
            parent_fd = -1;
            return;
        }

// get the address we were assigned
        getsockname(parent_fd, (struct sockaddr *)&parent_addr, &addrlen);
        

// wait for child connections
        listen(parent_fd, 1);
//printf("ForkWrapper::start %d: PARENT listening parent_fd=%d port=%d\n", 
//__LINE__, 
//parent_fd,
//ntohs(parent_addr.sin_port));
    }

    if(parent_fork)
    {
        memcpy(&parent_addr, &parent_fork->parent_addr, sizeof(parent_addr));
    }

	pid = fork();

	if(!pid)
	{
// Child process
		BC_Signals::reset_locks();

        socklen_t addrlen = sizeof(parent_addr);
        int flag = 1;
        child_fd = socket(AF_INET, SOCK_STREAM, 0);
        setsockopt(child_fd, IPPROTO_TCP, TCP_NODELAY, (char *)&flag, sizeof(int));
        if(connect(child_fd, (struct sockaddr*)&parent_addr, addrlen) < 0)
        {
            printf("ForkWrapper::start() %d: connect failed %s\n", 
                __LINE__, 
                strerror(errno));
            close(child_fd);
            child_fd = -1;
            return;
        }

        struct sockaddr_in child_addr;
        getsockname(child_fd, (struct sockaddr *)&child_addr, &addrlen);
//printf("ForkWrapper::start %d CHILD connected child_fd=%d port=%d\n", 
//__LINE__, child_fd, ntohs(child_addr.sin_port));
		init_child();
		child_loop();

        close(child_fd);
        child_fd = -1;
//printf("ForkWrapper::start %d CHILD closed\n", 
//__LINE__);
		exit(0);
	}
    else
    {
// continue parent process
        if(!parent_fork)
        {
            connect_child_fd();
        }
    }
}

void ForkWrapper::stop()
{
	send_command(EXIT_CODE, 
		0,
		0);
}

void ForkWrapper::connect_child_fd()
{
// the fd we accept connections from is temporarily stored
    if(parent_fork)
        child_fd = parent_fork->parent_fd;
    else
        child_fd = parent_fd;

// create the fd we communicate on
    socklen_t addrlen;
    child_fd = accept(child_fd, 
        (struct sockaddr *) &parent_addr,
        &addrlen);
//printf("ForkWrapper::connect_child_fd %d: PARENT connected parent_fd=%d child_fd=%d\n", 
//__LINE__, 
//parent_fd,
//child_fd);
}

void ForkWrapper::init_child()
{
	printf("ForkWrapper::init_child %d\n", __LINE__);
}

int ForkWrapper::handle_command()
{
	printf("ForkWrapper::handle_command %d\n", __LINE__);
	return 0;
}

void ForkWrapper::child_loop()
{
	int result = 0;
	const int debug = 0;

	while(!done)
	{
		if(debug) printf("ForkWrapper::run %d this=%p parent_fd=%d child_fd=%d\n", 
			__LINE__, 
			this,
			parent_fd,
			child_fd);

		result = read_command(0);



		if(debug) printf("ForkWrapper::run %d this=%p result=%d command_token=%d\n", 
			__LINE__, 
			this, 
			result, 
			command_token);

// server crashed
        if(result)
        {
            done = 1;
        }
        else
        {
// handle special commands
            switch(command_token)
            {
// read a result code outside a dummy ForkWrapper
                case READ_RESULT:
                    break;

		        case EXIT_CODE:
        	        done = 1;
                    break;

		        default:
    			    handle_command();
            }
        }
	}

//printf("ForkWrapper::child_loop %d parent_fd=%d child_fd=%d\n", 
//__LINE__, parent_fd, child_fd);
}


int ForkWrapper::send_command(int token, 
		unsigned char *data,
		int bytes)
{
	uint8_t header[sizeof(int) * 2];
// printf("ForkWrapper::send_command %d this=%p parent_fd=%d token=%d data=%p bytes=%d\n", 
// __LINE__, 
// this,
// parent_fd, 
// token,
// data,
// bytes);
	*(int*)(header + 0) = token;
	*(int*)(header + sizeof(int)) = bytes;

    int temp = write(child_fd, header, sizeof(header));
	if(data && bytes) temp = write(child_fd, data, bytes);
	return 0;
}

int ForkWrapper::read_command(int use_timeout)
{
	unsigned char header[sizeof(int) * 2];
    int result = 0;
//printf("ForkWrapper::read_command %d child_fd=%d\n", __LINE__, child_fd);
    if(!use_timeout)
    {
        result = read(child_fd, header, sizeof(header));
    }
    else
    {
    	result = read_timeout(child_fd, header, sizeof(header));
    }

    if(result < sizeof(header))
    {
        printf("ForkWrapper::read_command %d result=%d\n", __LINE__, result);
        return 1;
    }

//printf("ForkWrapper::read_command %d child_fd=%d\n", __LINE__, child_fd);
	command_token = *(int*)(header + 0);
	command_bytes = *(int*)(header + sizeof(int));

//printf("ForkWrapper::read_command %d command_token=%d command_bytes=%d\n", 
//__LINE__, 
//command_token, 
//command_bytes);
	if(command_bytes && command_allocated < command_bytes)
	{
		delete [] command_data;
		command_data = new unsigned char[command_bytes];
		command_allocated = command_bytes;
	}
	if(command_bytes) 
    {
        result = read_timeout(child_fd, command_data, command_bytes);
    }

    if(result < command_bytes)
    {
        printf("ForkWrapper::read_command %d result=%d\n", __LINE__, result);
        return 1;
    }
    else
    {
        return 0;
    }
}

int ForkWrapper::send_result(int64_t value, unsigned char *data, int data_size)
{
	unsigned char buffer[sizeof(int64_t) + sizeof(int)];
	*(int64_t*)(buffer + 0) = value;
	*(int*)(buffer + sizeof(int64_t)) = data_size;

// printf("ForkWrapper::send_result %d: %s child_fd=%d value=%d data_size=%d\n", 
// __LINE__, 
// title,
// child_fd,
// (int)value, 
// data_size);

	int temp = write(child_fd, buffer, sizeof(buffer));
	if(data && data_size) temp = write(child_fd, data, data_size);
	return 0;
}

// Return -1 if the sender is dead
int ForkWrapper::read_timeout(int fd, unsigned char *data, int size)
{
	fd_set rfds;
	struct timeval timeout_struct;
	int bytes_read = 0;

// Poll child status while doing timed reads
	while(bytes_read < size)
	{
		timeout_struct.tv_sec = 1;
		timeout_struct.tv_usec = 0;
		FD_ZERO(&rfds);
//		FD_SET(parent_fd, &rfds);
		FD_SET(fd, &rfds);
//		int result = select(child_fd + 1, &rfds, 0, 0, &timeout_struct);
		int result = select(fd + 1, &rfds, 0, 0, &timeout_struct);

		if(result <= 0 && !child_running()) return -1;


		if(result > 0)
		{
			result = read(fd, data + bytes_read, size - bytes_read);
			if(result <= 0) 
            {
// timeout or socket closed
                result = -1;
                break;
            }

            bytes_read += result;
		}
	}

	return bytes_read;
}

int64_t ForkWrapper::read_result()
{
	unsigned char buffer[sizeof(int64_t) + sizeof(int)];
//printf("ForkWrapper::read_result %d child_fd=%d\n", __LINE__, child_fd);

	if(read_timeout(child_fd, buffer, sizeof(buffer)) <= 0)
    {
        printf("ForkWrapper::read_result %d timed out\n", __LINE__);
        result_value = READ_RESULT_FAILED;
        return READ_RESULT_FAILED;
    }
//printf("ForkWrapper::read_result %d  child_fd=%d\n", __LINE__, child_fd);

	result_value = *(int64_t*)(buffer + 0);
	result_bytes = *(int*)(buffer + sizeof(int64_t));

// printf("ForkWrapper::read_result %d %s child_fd=%d result_value=%d result_bytes=%d\n", 
// __LINE__, 
// title,
// child_fd,
// (int)result_value,
// result_bytes);

	if(result_bytes && result_allocated < result_bytes)
	{
		delete [] result_data;
		result_data = new unsigned char[result_bytes];
		result_allocated = result_bytes;
	}

	if(result_bytes) 
	{
		if(read_timeout(child_fd, result_data, result_bytes) <= 0) 
		{
            printf("ForkWrapper::read_result %d timed out\n", __LINE__);
			return READ_RESULT_FAILED;
		}
	}
//printf("ForkWrapper::read_result %d  child_fd=%d\n", __LINE__, child_fd);

	return result_value;
}

// return 1 if the child is running
int ForkWrapper::child_running()
{
	char string[BCTEXTLEN];

    if(pid == 0)
    {
        printf("ForkWrapper::child_running %d: parent_fork=%p pid=0\n", 
            __LINE__, parent_fork);
        return 0;
    }

	sprintf(string, "/proc/%d/stat", pid);
	FILE *fd = fopen(string, "r");
	if(fd)
	{
		while(!feof(fd) && fgetc(fd) != ')')
			;

		fgetc(fd);
		int status = fgetc(fd);

//printf("ForkWrapper::child_running '%c'\n", status);
		fclose(fd);
		if(status == 'Z') 
		{
			printf("ForkWrapper::child_running %d: this=%p parent_fork=%p process %d dead\n", 
                __LINE__, 
                this,
                parent_fork,
                pid);
			return 0;
		}
		else
			return 1;
	}
	else
	{
		printf("ForkWrapper::child_running %d: this=%p parent_fork=%p process %d not found\n", 
            __LINE__, 
            this,
            parent_fork,
            pid);
		return 0;
	}
}

void ForkWrapper::setup_dummy(ForkWrapper *parent_fork, int pid)
{
//printf("ForkWrapper::setup_dummy %d this=%p\n", __LINE__, this);
    this->parent_fork = parent_fork;
    this->pid = pid;
    is_dummy = 1;
    connect_child_fd();
}



