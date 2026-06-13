#include "myfs.h"
#include <string.h>
#include <iostream>
#include <math.h>
#include <sstream>

const char *MyFs::MYFS_MAGIC = "MYFS";

MyFs::MyFs(BlockDeviceSimulator *blkdevsim_) : blkdevsim(blkdevsim_)
{
	myfs_header header;
	blkdevsim->read(0, sizeof(header), (char *)&header);

	if (strncmp(header.magic, MYFS_MAGIC, sizeof(header.magic)) != 0 ||
		(header.version != CURR_VERSION))
	{
		std::cout << "Did not find myfs instance on blkdev" << std::endl;
		std::cout << "Creating..." << std::endl;
		format();
		std::cout << "Finished!" << std::endl;
	}
}

void MyFs::format()
{

	// put the header in place

	myfs_header header;
	strncpy(header.magic, MYFS_MAGIC, sizeof(header.magic));
	header.version = CURR_VERSION;
	blkdevsim->write(0, sizeof(header), (const char *)&header);

	// TODO: put your format code here
	file_description fd;
	memset(&fd, 0, sizeof(fd));

	for (int i = 0; i < 100; i++)
	{

		int offset = START_TABLE_CONTENT + i * sizeof(file_description);
		// std::cout << "format: writing zeros at offset " << offset << std::endl;
		blkdevsim->write(offset, sizeof(fd), (const char *)&fd);
	}
}

void MyFs::create_file(std::string path_str, bool directory)
{

	for (int i = 0; i < 100; i++)
	{
		file_description fd;
		int offset = START_TABLE_CONTENT + i * sizeof(file_description);
		blkdevsim->read(offset, sizeof(fd), (char *)&fd);
		if (fd.name[0] == '\0')
		{
			strncpy(fd.name, path_str.c_str(), sizeof(fd.name));
			blkdevsim->write(offset, sizeof(fd), (const char *)&fd);
			return;
		}
		if (strcmp(fd.name, path_str.c_str()) == 0)
		{
			throw std::runtime_error("error: couldn't create a file,file allready exsist");
		}
		if (i == 99)
		{
			throw std::runtime_error("error: couldn't create a file,fs is full");
		}
	}
}

std::string MyFs::get_content(std::string path_str)
{

	for (int i = 0; i < 100; i++)
	{
		file_description fd;
		int offset = START_TABLE_CONTENT + i * sizeof(file_description);
		blkdevsim->read(offset, sizeof(fd), (char *)&fd);
		char buffer[fd.size];
		if (strcmp(fd.name, path_str.c_str()) == 0)
		{
			blkdevsim->read(fd.location, fd.size, buffer);
			return std::string(buffer, fd.size);
		}
	}
	throw std::runtime_error("file not found");
}

void MyFs::set_content(std::string path_str, std::string content)
{
	for (int i = 0; i < 100; i++)
	{
		// std::cout << "set_content: START_DATA=" << START_DATA << " offset=" << (START_DATA + i * MAX_FILE_SIZE) << std::endl;
		file_description fd;
		int offset_first = START_TABLE_CONTENT + i * sizeof(file_description);
		blkdevsim->read(offset_first, sizeof(fd), (char *)&fd);
		if (strcmp(fd.name, path_str.c_str()) == 0)
		{
			int offset = START_DATA + i * MAX_FILE_SIZE;
			blkdevsim->write(offset, content.size(), content.c_str());
			fd.size = content.size();
			fd.location = offset;
			blkdevsim->write(offset_first, sizeof(fd), (char *)&fd);
			return;
		}
	}
	throw std::runtime_error("didn't set content");
}

void MyFs::list_dir(std::string path_str)
{
	for (int i = 0; i < 100; i++)
	{
		file_description fd;
		int offset = START_TABLE_CONTENT + i * sizeof(file_description);
		blkdevsim->read(offset, sizeof(fd), (char *)&fd);
		// std::cout << "list: i=" << i << " offset=" << offset << " name[0]=" << (int)fd.name[0] << std::endl;
		if (fd.name[0] != '\0')
		{
			std::cout << fd.name << "      " << fd.size << std::endl;
		}
	}
}

void MyFs::remove_file(std::string path_str)
{
	for (int i = 0; i < 100; i++)
	{
		file_description fd;
		int offset = START_TABLE_CONTENT + i * sizeof(file_description);
		blkdevsim->read(offset, sizeof(fd), (char *)&fd);
		if (strcmp(fd.name, path_str.c_str()) == 0)
		{
			memset(&fd, 0, sizeof(fd));
			blkdevsim->write(offset, sizeof(fd), (char *)&fd);
			return;
		}
	}
	throw std::runtime_error("didn't remove the file");
}