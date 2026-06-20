#include "myfs.h"
#include <string.h>
#include <iostream>
#include <math.h>
#include <sstream>
#include <vector>

// On-disk layout: [header 5B][file table 100 x sizeof(file_description)][data area]
// Files inside a directory are stored with their full path as the name (e.g. "dirname/filename")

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

	file_description fd;
	memset(&fd, 0, sizeof(fd));
	// zero all file table entries so name[0]=='\0' marks every slot as free
	for (int i = 0; i < MAX_FILES; i++)
	{

		int offset = START_TABLE_CONTENT + i * sizeof(file_description);
		blkdevsim->write(offset, sizeof(fd), (const char *)&fd);
	}
}

// directory param unused: directory creation is handled by make_dir
void MyFs::create_file(std::string path_str, bool directory)
{
	size_t slash = path_str.find('/');
	std::string base_name = (slash != std::string::npos) ? path_str.substr(slash + 1) : path_str;
	if (base_name.size() > 20)
		throw std::runtime_error("error: file name exceeds 20 characters");
	if (path_str.size() > 41)
		throw std::runtime_error("error: file path exceeds maximum length");

	// if path contains '/', verify the parent directory exists
	if (slash != std::string::npos)
	{
		std::string parent = path_str.substr(0, slash);
		bool parent_found = false;
		for (int i = 0; i < MAX_FILES; i++)
		{
			file_description fd;
			int offset = START_TABLE_CONTENT + i * sizeof(file_description);
			blkdevsim->read(offset, sizeof(fd), (char *)&fd);
			if (strcmp(fd.name, parent.c_str()) == 0 && fd.d == 1)
			{
				parent_found = true;
				break;
			}
		}
		if (!parent_found)
			throw std::runtime_error("error: parent directory does not exist");
	}

	for (int i = 0; i < MAX_FILES; i++)
	{
		file_description fd;
		int offset = START_TABLE_CONTENT + i * sizeof(file_description);
		blkdevsim->read(offset, sizeof(fd), (char *)&fd);
		if (strcmp(fd.name, path_str.c_str()) == 0)
			throw std::runtime_error("error: couldn't create a file,file already exists");
	}

	for (int i = 0; i < MAX_FILES; i++)
	{
		file_description fd;
		int offset = START_TABLE_CONTENT + i * sizeof(file_description);
		blkdevsim->read(offset, sizeof(fd), (char *)&fd);
		if (fd.name[0] == '\0')
		{
			memset(&fd, 0, sizeof(fd));
			strncpy(fd.name, path_str.c_str(), sizeof(fd.name));
			blkdevsim->write(offset, sizeof(fd), (const char *)&fd);
			return;
		}
	}
	throw std::runtime_error("error: couldn't create a file,fs is full");
}

std::string MyFs::get_content(std::string path_str)
{

	for (int i = 0; i < MAX_FILES; i++)
	{
		file_description fd;
		int offset = START_TABLE_CONTENT + i * sizeof(file_description);
		blkdevsim->read(offset, sizeof(fd), (char *)&fd);

		if (strcmp(fd.name, path_str.c_str()) == 0)
		{
			if (fd.d == 1)
				throw std::runtime_error("error: cannot cat a directory");
			if (fd.size == 0)
				return "";
			// location and size were stored in the file table by set_content
			std::vector<char> buffer(fd.size);
			blkdevsim->read(fd.location, fd.size, buffer.data());
			return std::string(buffer.data(), fd.size);
		}
	}
	throw std::runtime_error("error: file not found");
}

void MyFs::set_content(std::string path_str, std::string content)
{
	for (int i = 0; i < MAX_FILES; i++)
	{

		file_description fd;
		// each file gets a fixed-size slot in the data area based on its table index
		int offset_first = START_TABLE_CONTENT + i * sizeof(file_description);
		blkdevsim->read(offset_first, sizeof(fd), (char *)&fd);
		if (strcmp(fd.name, path_str.c_str()) == 0)
		{
			if (fd.d == 1)
				throw std::runtime_error("error: cannot edit a directory");
			if (content.size() > (size_t)MAX_FILE_SIZE)
			{
				throw std::runtime_error("error: content exceeds max file size");
			}
			int offset = START_DATA + i * MAX_FILE_SIZE;
			// write content to data area, then update metadata in file table
			blkdevsim->write(offset, content.size(), content.c_str());
			fd.size = content.size();
			fd.location = offset;
			blkdevsim->write(offset_first, sizeof(fd), (char *)&fd);
			return;
		}
	}
	throw std::runtime_error("error: file not found");
}

void MyFs::list_dir(std::string path_str)
{
	if (path_str != "/")
	{
		// verify the target directory exists before listing
		bool dir_exists = false;
		for (int i = 0; i < MAX_FILES; i++)
		{
			file_description fd;
			int offset = START_TABLE_CONTENT + i * sizeof(file_description);
			blkdevsim->read(offset, sizeof(fd), (char *)&fd);
			if (strcmp(fd.name, path_str.c_str()) == 0 && fd.d == 1)
			{
				dir_exists = true;
				break;
			}
		}
		if (!dir_exists)
			throw std::runtime_error("error: directory not found");
	}

	for (int i = 0; i < MAX_FILES; i++)
	{
		file_description fd;
		int offset = START_TABLE_CONTENT + i * sizeof(file_description);
		blkdevsim->read(offset, sizeof(fd), (char *)&fd);
		if (fd.name[0] != '\0')
		{
			// "/" means root: show only top-level entries (names without '/')
			if (path_str == "/")
			{
				if (strchr(fd.name, '/') != nullptr)
					continue;
				std::string display = fd.d ? std::string(fd.name) + "/" : std::string(fd.name);
				std::cout << display << "      " << fd.size << std::endl;
			}
			else
			{
				// files inside a dir are stored as "dirname/filename", so filter by prefix
				std::string prefix = path_str + "/";
				if (strncmp(fd.name, prefix.c_str(), prefix.size()) == 0)
				{
					std::string child = fd.name + prefix.size();
					std::string display = fd.d ? child + "/" : child;
					std::cout << display << "      " << fd.size << std::endl;
				}
			}
		}
	}
}

void MyFs::remove_file(std::string path_str)
{
	for (int i = 0; i < MAX_FILES; i++)
	{
		file_description fd;
		int offset = START_TABLE_CONTENT + i * sizeof(file_description);
		blkdevsim->read(offset, sizeof(fd), (char *)&fd);
		if (strcmp(fd.name, path_str.c_str()) == 0)
		{
			if (fd.d == 1)
				throw std::runtime_error("error: cannot rm a directory, use rmdir");
			// zero the entire entry to mark slot as free (name[0] == '\0' signals empty)
			memset(&fd, 0, sizeof(fd));
			blkdevsim->write(offset, sizeof(fd), (char *)&fd);
			return;
		}
	}
	throw std::runtime_error("error: file not found");
}

void MyFs::make_dir(std::string path_str)
{
	if (path_str.size() > 20)
		throw std::runtime_error("error: directory name exceeds 20 characters");

	for (int i = 0; i < MAX_FILES; i++)
	{
		file_description fd;
		int offset = START_TABLE_CONTENT + i * sizeof(file_description);
		blkdevsim->read(offset, sizeof(fd), (char *)&fd);
		if (strcmp(fd.name, path_str.c_str()) == 0)
			throw std::runtime_error("error: couldn't create a directory,directory already exists");
	}

	for (int i = 0; i < MAX_FILES; i++)
	{
		file_description fd;
		int offset = START_TABLE_CONTENT + i * sizeof(file_description);
		blkdevsim->read(offset, sizeof(fd), (char *)&fd);
		if (fd.name[0] == '\0')
		{
			memset(&fd, 0, sizeof(fd));
			strncpy(fd.name, path_str.c_str(), sizeof(fd.name));
			// mark as directory so ls and mv can distinguish from regular files
			fd.d = 1;
			blkdevsim->write(offset, sizeof(fd), (const char *)&fd);
			return;
		}
	}
	throw std::runtime_error("error: couldn't create a directory,fs is full");
}

void MyFs::remove_dir(std::string path_str)
{
	// must scan all entries to delete both the dir and its children
	bool deleted = false;
	for (int i = 0; i < MAX_FILES; i++)
	{
		file_description fd;
		int offset = START_TABLE_CONTENT + i * sizeof(file_description);
		blkdevsim->read(offset, sizeof(fd), (char *)&fd);
		std::string prefix = path_str + "/";
		// match the directory entry itself, or any file inside it (prefix "dirname/")
		if (strcmp(fd.name, path_str.c_str()) == 0 && fd.d != 1)
			throw std::runtime_error("error: not a directory");
		if (strcmp(fd.name, path_str.c_str()) == 0 || strncmp(fd.name, prefix.c_str(), prefix.size()) == 0)
		{
			// zero the entire entry to mark it as free
			memset(&fd, 0, sizeof(fd));
			blkdevsim->write(offset, sizeof(fd), (char *)&fd);
			deleted = true;
		}
	}

	if (!deleted)
	{
		throw std::runtime_error("error: directory not found");
	}
}

void MyFs::move(std::string src, std::string dest)
{
	if (dest.size() > 41)
		throw std::runtime_error("error: destination name exceeds maximum length");

	std::string basename_src = src.substr(src.find_last_of('/') + 1);

	bool found = false;
	for (int i = 0; i < MAX_FILES; i++)
	{
		file_description fd;
		int offset = START_TABLE_CONTENT + i * sizeof(file_description);
		blkdevsim->read(offset, sizeof(fd), (char *)&fd);
		if (strcmp(fd.name, src.c_str()) == 0)
		{
			// default: rename directly to dest; overridden below if dest is an existing directory
			std::string new_name = dest;
			for (int j = 0; j < MAX_FILES; j++)
			{
				file_description tmp;
				int tmp_offset = START_TABLE_CONTENT + j * sizeof(file_description);
				blkdevsim->read(tmp_offset, sizeof(tmp), (char *)&tmp);
				if (strcmp(tmp.name, dest.c_str()) == 0 && tmp.d == 1)
				{
					new_name = dest + "/" + basename_src;
				}
			}

			if (new_name.size() > 41)
				throw std::runtime_error("error: destination name exceeds maximum length");

			if (new_name == src)
			{
				found = true;
				continue;
			}

			// reject move if destination name already exists
			for (int j = 0; j < MAX_FILES; j++)
			{
				file_description tmp;
				int tmp_offset = START_TABLE_CONTENT + j * sizeof(file_description);
				blkdevsim->read(tmp_offset, sizeof(tmp), (char *)&tmp);
				if (strcmp(tmp.name, new_name.c_str()) == 0)
					throw std::runtime_error("error: destination already exists");
			}

			strncpy(fd.name, new_name.c_str(), sizeof(fd.name));
			blkdevsim->write(offset, sizeof(fd), (char *)&fd);
			found = true;

			// if src is a directory, update all its children to the new path
			if (fd.d == 1)
			{
				std::string prefix = src + "/";
				for (int j = 0; j < MAX_FILES; j++)
				{
					file_description tmp;
					int tmp_offset = START_TABLE_CONTENT + j * sizeof(file_description);
					blkdevsim->read(tmp_offset, sizeof(tmp), (char *)&tmp);
					if (strncmp(tmp.name, prefix.c_str(), prefix.size()) == 0)
					{
						std::string child_suffix = std::string(tmp.name).substr(prefix.size());
						std::string child_new_name = new_name + "/" + child_suffix;
						if (child_new_name.size() > 41)
							throw std::runtime_error("error: resulting child path exceeds maximum length");
						strncpy(tmp.name, child_new_name.c_str(), sizeof(tmp.name));
						blkdevsim->write(tmp_offset, sizeof(tmp), (char *)&tmp);
					}
				}
			}
		}
	}
	if (!found)
	{
		throw std::runtime_error("error: source file/directory not found");
	}
}