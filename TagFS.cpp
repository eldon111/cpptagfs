#define FUSE_USE_VERSION  26
   
#include <fuse.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <vector>
#include <sstream>
#include "TagIndex.cpp"
#include "Tag.cpp"

TagIndex tagIndex;

std::string mountPath;
std::string filesPath;

//std::vector<std::string>::iterator it;
std::vector<std::string>::iterator vit;
std::unordered_set<std::string>::iterator sit;

static std::vector<std::string> &split(const std::string &s, char delim, std::vector<std::string> &elems) {
    std::stringstream ss(s);
    std::string item;
    while(std::getline(ss, item, delim)) {
        elems.push_back(item);
    }
    return elems;
}


static std::vector<std::string> split(const std::string &s, char delim) {
    std::vector<std::string> elems;
    return split(s, delim, elems);
}

static std::string getFilename(const char * path) {
	std::string ret (path);
	size_t pos = ret.rfind('/'); //strrchr(path, '/');
	return ret.substr(pos + 1);
	//return strncpy(std::string to, pos + 1, strlen(path) - pos);
}

static std::vector<std::string> getTagNamesFromPath(const char * path) {
	std::vector<std::string> retVal;
	std::string strPath (path);
	
	if (strPath.compare("/") != 0) {
		/*std::istringstream is (strPath);
		std::string part;
		while (getline(is, part, '/'))
			retVal.push_back(part);*/
			
		/*char * token = strtok(strPath.c_str() + 1, "/");
		while (token != NULL) {
			retVal.push_back(token);
			token = strtok(NULL, "/");
		}*/
		
		//std::string::iterator mark = strPath.begin();
		/*size_t mark = 0;
		size_t found = 0;
		while (mark != std::string::npos) {
			found = strPath.find('/', ++mark);
			retVal.push_back(strPath.substr(mark, found - mark));
			mark = found;
		}*/
		
		return split(strPath.substr(1), '/', retVal);
		
	}
	return retVal;
}

static std::vector<std::string> getFolderTagNamesFromPath(const char * path) {
	std::vector<std::string> v = getTagNamesFromPath(path);
	v.pop_back();
	return v;
}

static int
tagfs_getattr(const char *path, struct stat *stbuf)
{
	std::cout << "GetAttr: " << path << std::endl;

	if (path != NULL) {

		//if (path.contains("???")) {
		if (strstr(path, "???") != NULL) {
			tagIndex.printInfo();
			return -ENOENT;
		}

		//if (path.equals("/")) {
		if (strcmp(path, "/") == 0) {
			int res = lstat(filesPath.c_str(), stbuf);
			if (res == -1) {
				return -errno;
			}
			//stat.setMode(NodeType.DIRECTORY, true, true, true, true, false,
					//true, true, false, true);
			return 0;
		}
		
		std::string filename = getFilename(path);
		
		if (!tagIndex.containsTag(filename)) {
			//System.out.println("\tTag does not exist yet");
			std::cout << "    Tag does not exist yet" << std::endl;

			return -ENOENT;
		}
		
		if (tagIndex.getTag(filename).isFile()) {
			//System.out.println("\tThis is a file");
			std::cout << "  This is a file" << std::endl;

			//String[] tagNames = getFolderTagNamesFromPath(path);
			std::vector<std::string> tagNames = getFolderTagNamesFromPath(path);
			for (vit = tagNames.begin(); vit != tagNames.end(); ++vit) {
				if (!tagIndex.getTag(filename).containsReference(*vit))
					return -ENOENT;
			}
			//return fileIndex.getFile(filename).getattr(stat);
			//return tagfs_fgetattr(path, );
		} else {
			std::cout << "This is a dir" << std::endl;
			//System.out.println("\tThis is a dir");
			//stat.setMode(NodeType.DIRECTORY, true, true, true, true, false,
			//		true, true, false, true);
			//return 0;
		}
		
		int res = lstat((filesPath + "/" + filename).c_str(), stbuf);
		if (res == -1) {
			return -errno;
		}
		return 0;
	}

	return -ENOENT;
}

static int
tagfs_fgetattr(const char *path, struct stat *stbuf,
				  struct fuse_file_info *fi)
{
	std::cout << "fgetattr" << std:: endl;
	
	int res;

	(void)path;

	res = fstat(fi->fh, stbuf);
	if (res == -1) {
		return -errno;
	}

	return 0;
}

static int
tagfs_readlink(const char *path, char *buf, size_t size)
{
	int res;

	res = readlink(path, buf, size - 1);
	if (res == -1) {
		return -errno;
	}

	buf[res] = '\0';

	return 0;
}

struct tagfs_dirp {
	DIR *dp;
	struct dirent *entry;
	off_t offset;
};

static int
tagfs_opendir(const char *path, struct fuse_file_info *fi)
{
	/*int res;

	struct tagfs_dirp *d = malloc(sizeof(struct tagfs_dirp));
	if (d == NULL) {
		return -ENOMEM;
	}

	d->dp = opendir(path);
	if (d->dp == NULL) {
		res = -errno;
		free(d);
		return res;
	}

	d->offset = 0;
	d->entry = NULL;

	fi->fh = (unsigned long)d;*/

	return 0;
}

static inline struct tagfs_dirp *
get_dirp(struct fuse_file_info *fi)
{
	return (struct tagfs_dirp *)(uintptr_t)fi->fh;
}

static int
tagfs_readdir(const char *path, void *buf, fuse_fill_dir_t filler,
				 off_t offset, struct fuse_file_info *fi)
{
	std::cout << "ReadDir : " << path << std::endl;

	if (path == NULL) {
		return -ENOENT;
	}

	std::vector<std::string> dirNames = getTagNamesFromPath(path);
	std::unordered_set<std::string> fileNames;
	//Collection<String> fileNames = new HashSet<String>();

	if (dirNames.size() == 0) { // root dir
		std::vector<std::string> tagNames = tagIndex.getAllTagNames();
		for (vit = tagNames.begin(); vit != tagNames.end(); ++vit) {
			filler(buf, (*vit).c_str(), NULL, 0);
		}
		return 0;
	} else {
		//fileNames.addAll(tagIndex.getTag(dirNames[0]).getRefs());
		std::unordered_set<std::string> refs = tagIndex.getTag(dirNames[0]).getRefs();
		fileNames.insert(refs.begin(), refs.end());

		//for (int i = 1; i < dirNames.size(); i++) {
		for (vit = dirNames.begin(); vit != dirNames.end(); ++vit) {
			//Iterator<String> it = fileNames.iterator();
			sit = fileNames.begin();
			while (sit != fileNames.end()) {
				//char * file = *sit;
				if (!tagIndex.getTag(*vit).containsReference(*sit)) {
					//vit.remove();
					dirNames.erase(vit);
				}
				sit++;
			}
			if (fileNames.empty()) {
				return 0;
			}
		}
	}

	// get directories to display
	//HashSet<String> dirs = new HashSet<String>();
	std::unordered_set<std::string> dirs;
	//for (String fileName : fileNames) {
	for (sit = fileNames.begin(); sit != fileNames.end(); ++sit) {
		//dirs.addAll(tagIndex.getTag(fileName).getRefs());
		std::unordered_set<std::string> refs = tagIndex.getTag(*sit).getRefs();
		dirs.insert(refs.begin(), refs.end());
	}
	//for (String dirName : dirNames) {
	for (vit = dirNames.begin(); vit != dirNames.end(); ++vit) {// remove tags we are already under
		dirs.erase(*vit);
	}

	//filler.add(dirs);
	//filler.add(fileNames);
	
	for (sit = dirs.begin(); sit != dirs.end(); ++sit) {
		filler(buf, (*sit).c_str(), NULL, 0);
	}
	for (sit = fileNames.begin(); sit != fileNames.end(); ++sit) {
		filler(buf, (*sit).c_str(), NULL, 0);
	}

	return 0;
	
	
	/*struct tagfs_dirp *d = get_dirp(fi);

	(void)path;

	if (offset != d->offset) {
		seekdir(d->dp, offset);
		d->entry = NULL;
		d->offset = offset;
	}

	while (1) {
		struct stat st;
		off_t nextoff;

		if (!d->entry) {
			d->entry = readdir(d->dp);
			if (!d->entry) {
				break;
			}
		}

		memset(&st, 0, sizeof(st));
		st.st_ino = d->entry->d_ino;
		st.st_mode = d->entry->d_type << 12;
		nextoff = telldir(d->dp);
		if (filler(buf, d->entry->d_name, &st, nextoff)) {
			break;
		}

		d->entry = NULL;
		d->offset = nextoff;
	}

	return 0;*/
}

static int
tagfs_releasedir(const char *path, struct fuse_file_info *fi)
{
	/*struct tagfs_dirp *d = get_dirp(fi);

	(void)path;

	closedir(d->dp);
	free(d);*/

	return 0;
}

static int
tagfs_mknod(const char *path, mode_t mode, dev_t rdev)
{
	int res;
	
	std::string file = filesPath + "/" + getFilename(path);

	if (S_ISFIFO(mode)) {
		res = mkfifo(file.c_str(), mode);
	} else {
		res = mknod(file.c_str(), mode, rdev);
	}

	if (res == -1) {
		return -errno;
	}
	
	tagIndex.addTag(getFilename(path), true);

	return 0;
}

static int
tagfs_mkdir(const char *path, mode_t mode)
{
	std::cout << "mkdir" << std::endl;
	
	int res;

	//String[] newTags = path.substring(1).split("/");
	/*vector <char *> newTags;
	for (String s : newTags) {
		tagIndex.addTag(s);
	}*/
	std::string newTag = getFilename(path);
	tagIndex.addTag(newTag);
	
	res = mkdir((filesPath + "/" + newTag).c_str(), mode);
	if (res == -1) {
		return -errno;
	}

	return 0;
}

static int
tagfs_unlink(const char *path)
{
	//System.out.println("unlink");
	std::cout << "unlink" << std::endl;
	std::string filename = getFilename(path);
	//Tag file = tagIndex.getTag(filename);
	std::unordered_set<std::string> refs = tagIndex.getTag(filename).getRefs();
	for (sit = refs.begin(); sit != refs.end(); ++sit) {
		tagIndex.getTag(*sit).removeReference(filename);
	}
	tagIndex.removeTag(filename);
	
	int res;

	res = unlink((filesPath + "/" + filename).c_str());
	if (res == -1) {
		return -errno;
	}

	return 0;
}

static int
tagfs_rmdir(const char *path)
{
	std::cout << "rmdir : " << path << std::endl;

	tagIndex.removeTag(getFilename(path));

	int res;

	res = rmdir((filesPath + "/" + getFilename(path)).c_str());
	if (res == -1) {
		return -errno;
	}

	return 0;
}

static int
tagfs_symlink(const char *from, const char *to)
{
	/*int res;

	res = symlink(from, to);
	if (res == -1) {
		return -errno;
	}*/

	return 0;
}

static int
tagfs_rename(const char *from, const char *to)
{
	int res;
	std::string redirFrom (filesPath + "/" + getFilename(from));
	std::string redirTo (filesPath + "/" + getFilename(to));

	res = rename(redirFrom.c_str(), redirTo.c_str());
	if (res == -1) {
		return -errno;
	}
	
	Tag & tagTo = tagIndex.addTag(getFilename(to));
	Tag & tagFrom = tagIndex.getTag(getFilename(from));
	
	tagTo.getRefs().insert(tagFrom.getRefs().begin(), tagFrom.getRefs().end());
	for (sit = tagTo.getRefs().begin(); sit != tagTo.getRefs().end(); ++sit) {
		tagIndex.getTag(*sit).removeReference(tagTo.getName());
	}
	tagIndex.removeTag(tagFrom);

	return 0;
}

/*static int
tagfs_exchange(const char *path1, const char *path2, unsigned long options)
{
	int res;

	res = exchangedata(filesPath + "/" + getFilename(path1), filesPath + "/" + getFilename(path2), options);
	if (res == -1) {
		return -errno;
	}

	return 0;
}*/

static int
tagfs_link(const char *from, const char *to)
{
	/*int res;

	res = link(from, to);
	if (res == -1) {
		return -errno;
	}*/

	return 0;
}

/*static int
tagfs_fsetattr_x(const char *path, struct setattr_x *attr,
					struct fuse_file_info *fi)
{
	int res;
	uid_t uid = -1;
	gid_t gid = -1;
	
	char * filename = filesPath + "/" + getFilename(path);

	if (SETATTR_WANTS_MODE(attr)) {
		res = lchmod(filename, attr->mode);
		if (res == -1) {
			return -errno;
		}
	}

	if (SETATTR_WANTS_UID(attr)) {
		uid = attr->uid;
	}

	if (SETATTR_WANTS_GID(attr)) {
		gid = attr->gid;
	}

	if ((uid != -1) || (gid != -1)) {
		res = lchown(path, uid, gid);
		if (res == -1) {
			return -errno;
		}
	}

	if (SETATTR_WANTS_SIZE(attr)) {
		if (fi) {
			res = ftruncate(fi->fh, attr->size);
		} else {
			res = truncate(filename, attr->size);
		}
		if (res == -1) {
			return -errno;
		}
	}

	if (SETATTR_WANTS_MODTIME(attr)) {
		struct timeval tv[2];
		if (!SETATTR_WANTS_ACCTIME(attr)) {
			gettimeofday(&tv[0], NULL);
		} else {
			tv[0].tv_sec = attr->acctime.tv_sec;
			tv[0].tv_usec = attr->acctime.tv_nsec / 1000;
		}
		tv[1].tv_sec = attr->modtime.tv_sec;
		tv[1].tv_usec = attr->modtime.tv_nsec / 1000;
		res = utimes(filename, tv);
		if (res == -1) {
			return -errno;
		}
	}

	if (SETATTR_WANTS_CRTIME(attr)) {
		struct attrlist attributes;

		attributes.bitmapcount = ATTR_BIT_MAP_COUNT;
		attributes.reserved = 0;
		attributes.commonattr = ATTR_CMN_CRTIME;
		attributes.dirattr = 0;
		attributes.fileattr = 0;
		attributes.forkattr = 0;
		attributes.volattr = 0;

		res = setattrlist(filename, &attributes, &attr->crtime,
				  sizeof(struct timespec), FSOPT_NOFOLLOW);

		if (res == -1) {
			return -errno;
		}
	}

	if (SETATTR_WANTS_CHGTIME(attr)) {
		struct attrlist attributes;

		attributes.bitmapcount = ATTR_BIT_MAP_COUNT;
		attributes.reserved = 0;
		attributes.commonattr = ATTR_CMN_CHGTIME;
		attributes.dirattr = 0;
		attributes.fileattr = 0;
		attributes.forkattr = 0;
		attributes.volattr = 0;

		res = setattrlist(filename, &attributes, &attr->chgtime,
				  sizeof(struct timespec), FSOPT_NOFOLLOW);

		if (res == -1) {
			return -errno;
		}
	}

	if (SETATTR_WANTS_BKUPTIME(attr)) {
		struct attrlist attributes;

		attributes.bitmapcount = ATTR_BIT_MAP_COUNT;
		attributes.reserved = 0;
		attributes.commonattr = ATTR_CMN_BKUPTIME;
		attributes.dirattr = 0;
		attributes.fileattr = 0;
		attributes.forkattr = 0;
		attributes.volattr = 0;

		res = setattrlist(filename, &attributes, &attr->bkuptime,
				  sizeof(struct timespec), FSOPT_NOFOLLOW);

		if (res == -1) {
			return -errno;
		}
	}

	if (SETATTR_WANTS_FLAGS(attr)) {
		res = lchflags(filename, attr->flags);
		if (res == -1) {
			return -errno;
		}
	}

	return 0;
}*/

/*static int
tagfs_setattr_x(const char *path, struct setattr_x *attr)
{
	return tagfs_fsetattr_x(path, attr, (struct fuse_file_info *)0);
}*/

/*static int
tagfs_getxtimes(const char *path, struct timespec *bkuptime,
				   struct timespec *crtime)
{
	int res = 0;
	struct attrlist attributes;
	
	char * filename = filesPath + "/" + getFilename(path);

	attributes.bitmapcount = ATTR_BIT_MAP_COUNT;
	attributes.reserved    = 0;
	attributes.commonattr  = 0;
	attributes.dirattr     = 0;
	attributes.fileattr    = 0;
	attributes.forkattr    = 0;
	attributes.volattr     = 0;



	struct xtimeattrbuf {
		uint32_t size;
		struct timespec xtime;
	} __attribute__ ((packed));


	struct xtimeattrbuf buf;

	attributes.commonattr = ATTR_CMN_BKUPTIME;
	res = getattrlist(filename, &attributes, &buf, sizeof(buf), FSOPT_NOFOLLOW);
	if (res == 0) {
		(void)memcpy(bkuptime, &(buf.xtime), sizeof(struct timespec));
	} else {
		(void)memset(bkuptime, 0, sizeof(struct timespec));
	}

	attributes.commonattr = ATTR_CMN_CRTIME;
	res = getattrlist(filename, &attributes, &buf, sizeof(buf), FSOPT_NOFOLLOW);
	if (res == 0) {
		(void)memcpy(crtime, &(buf.xtime), sizeof(struct timespec));
	} else {
		(void)memset(crtime, 0, sizeof(struct timespec));
	}

	return 0;
}*/

static int
tagfs_create(const char *path, mode_t mode, struct fuse_file_info *fi)
{
	std::cout << "Create" << std::endl;

	std::string filename = getFilename(path);
	std::string redir = filesPath + "/" + filename;

	//Tag newTag;
	if (tagIndex.containsTag(filename)) {
		//tagIndex.getTag(filename);
	} else {
		tagIndex.addTag(filename, true);
		//if (fileIndex.getFile(filename).create(mode, info) != 0)
		//	return -ErrorCodes.EACCES;
	}
	Tag & newTag = tagIndex.getTag(filename);
	std::cout << "\t" + newTag.getName() << std::endl;
	
	std::vector<std::string> tagRefs = getFolderTagNamesFromPath(path);
	//for (Tag tagRef : tagRefs) {
	for (vit = tagRefs.begin(); vit != tagRefs.end(); ++vit) {
		std::cout << "\tadd to tag: " << *vit << std::endl;
		newTag.addReference(*vit);
		tagIndex.getTag(*vit).addReference(newTag.getName());
	}
	
	int fd;
	fd = open(redir.c_str(), fi->flags, mode);
	if (fd == -1) {
		return -errno;
	}

	fi->fh = fd;
	return 0;
		
	/*int fd;
	char * filename = filesPath + "/" + getFilename(path);

	fd = open(filename, fi->flags, mode);
	if (fd == -1) {
		return -errno;
	}

	fi->fh = fd;
	return 0;*/
}

static int
tagfs_open(const char *path, struct fuse_file_info *fi)
{
	int fd;
	std::string redir = filesPath + "/" + getFilename(path);

	fd = open(redir.c_str(), fi->flags);
	if (fd == -1) {
		return -errno;
	}

	fi->fh = fd;
	return 0;
}

static int
tagfs_read(const char *path, char *buf, size_t size, off_t offset,
			  struct fuse_file_info *fi)
{
	int res;

	(void)path;
	res = pread(fi->fh, buf, size, offset);
	if (res == -1) {
		res = -errno;
	}

	return res;
}

static int
tagfs_write(const char *path, const char *buf, size_t size,
			   off_t offset, struct fuse_file_info *fi)
{
	int res;

	(void)path;

	res = pwrite(fi->fh, buf, size, offset);
	if (res == -1) {
		res = -errno;
	}

	return res;
}

static int
tagfs_statfs(const char *path, struct statvfs *stbuf)
{
	int res;
	std::string redir = filesPath + "/" + getFilename(path);

	res = statvfs(redir.c_str(), stbuf);
	if (res == -1) {
		return -errno;
	}

	return 0;
}

static int
tagfs_flush(const char *path, struct fuse_file_info *fi)
{
	int res;

	(void)path;

	res = close(dup(fi->fh));
	if (res == -1) {
		return -errno;
	}

	return 0;
}

static int
tagfs_release(const char *path, struct fuse_file_info *fi)
{
	(void)path;

	close(fi->fh);

	return 0;
}

static int
tagfs_fsync(const char *path, int isdatasync, struct fuse_file_info *fi)
{
	int res;

	(void)path;

	(void)isdatasync;

	res = fsync(fi->fh);
	if (res == -1) {
		return -errno;
	}

	return 0;
}

static int
tagfs_setxattr(const char *path, const char *name, const char *value, size_t size, int flags)
{
	/*int res;
	char * redir = filesPath + "/" + getFilename(path);

	if (!strncmp(name, XATTR_APPLE_PREFIX, sizeof(XATTR_APPLE_PREFIX) - 1)) {
		flags &= ~(XATTR_NOSECURITY);
	}

	if (!strcmp(name, A_KAUTH_FILESEC_XATTR)) {

		char new_name[MAXPATHLEN];

		memcpy(new_name, A_KAUTH_FILESEC_XATTR, sizeof(A_KAUTH_FILESEC_XATTR));
		memcpy(new_name, G_PREFIX, sizeof(G_PREFIX) - 1);

		res = setxattr(redir, new_name, value, size, position, flags);

	} else {
		res = setxattr(redir, name, value, size, position, flags);
	}

	if (res == -1) {
		return -errno;
	}*/

	return 0;
}

static int
tagfs_getxattr(const char *path, const char *name, char *value, size_t size)
{
	/*int res;
	char * redir = filesPath + "/" + getFilename(path);

	if (strcmp(name, A_KAUTH_FILESEC_XATTR) == 0) {

		char new_name[MAXPATHLEN];

		memcpy(new_name, A_KAUTH_FILESEC_XATTR, sizeof(A_KAUTH_FILESEC_XATTR));
		memcpy(new_name, G_PREFIX, sizeof(G_PREFIX) - 1);

		res = getxattr(redir, new_name, value, size, position, XATTR_NOFOLLOW);

	} else {
		res = getxattr(redir, name, value, size, position, XATTR_NOFOLLOW);
	}

	if (res == -1) {
		return -errno;
	}*/

	return 0;
}

static int
tagfs_listxattr(const char *path, char *list, size_t size)
{
	/*char * redir = filesPath + "/" + getFilename(path);
	
	ssize_t res = listxattr(redir, list, size, XATTR_NOFOLLOW);
	if (res > 0) {
		if (list) {
			size_t len = 0;
			char *curr = list;
			do { 
				size_t thislen = strlen(curr) + 1;
				if (strcmp(curr, G_KAUTH_FILESEC_XATTR) == 0) {
					memmove(curr, curr + thislen, res - len - thislen);
					res -= thislen;
					break;
				}
				curr += thislen;
				len += thislen;
			} while (len < res);
		} else {*/
			/*
			ssize_t res2 = getxattr(path, G_KAUTH_FILESEC_XATTR, NULL, 0, 0,
									XATTR_NOFOLLOW);
			if (res2 >= 0) {
				res -= sizeof(G_KAUTH_FILESEC_XATTR);
			}
			*/
		/*}
	}

	if (res == -1) {
		return -errno;
	}*/

	return 0;
}

static int
tagfs_removexattr(const char *path, const char *name)
{
	/*int res;
	char * redir = filesPath + "/" + getFilename(path);

	if (strcmp(name, A_KAUTH_FILESEC_XATTR) == 0) {

		char new_name[MAXPATHLEN];

		memcpy(new_name, A_KAUTH_FILESEC_XATTR, sizeof(A_KAUTH_FILESEC_XATTR));
		memcpy(new_name, G_PREFIX, sizeof(G_PREFIX) - 1);

		res = removexattr(redir, new_name, XATTR_NOFOLLOW);

	} else {
		res = removexattr(redir, name, XATTR_NOFOLLOW);
	}

	if (res == -1) {
		return -errno;
	}*/

	return 0;
}

void *
tagfs_init(struct fuse_conn_info *conn)
{
	//FUSE_ENABLE_SETVOLNAME(conn);
	//FUSE_ENABLE_XTIMES(conn);

	return NULL;
}

void
tagfs_destroy(void *userdata)
{
	/* nothing */
}

struct fuse_operations tagfs_oper;

int main(int argc, char *argv[])
{
	if (argc < 3) {
		return 0;
	} else {
		mountPath = argv[1];
		filesPath = argv[argc - 1];
	}
	/*mountPath = argv[1];
	filesPath = "/home/eldon/files";*/
	
	tagfs_oper.init        = tagfs_init;
	tagfs_oper.destroy     = tagfs_destroy;
	tagfs_oper.getattr     = tagfs_getattr;
	tagfs_oper.fgetattr    = tagfs_fgetattr;
/*  .access      = tagfs_access, */
	tagfs_oper.readlink    = tagfs_readlink;
	tagfs_oper.opendir     = tagfs_opendir;
	tagfs_oper.readdir     = tagfs_readdir;
	tagfs_oper.releasedir  = tagfs_releasedir;
	tagfs_oper.mknod       = tagfs_mknod;
	tagfs_oper.mkdir       = tagfs_mkdir;
	tagfs_oper.symlink     = tagfs_symlink;
	tagfs_oper.unlink      = tagfs_unlink;
	tagfs_oper.rmdir       = tagfs_rmdir;
	tagfs_oper.rename      = tagfs_rename;
	tagfs_oper.link        = tagfs_link;
	tagfs_oper.create      = tagfs_create;
	tagfs_oper.open        = tagfs_open;
	tagfs_oper.read        = tagfs_read;
	tagfs_oper.write       = tagfs_write;
	tagfs_oper.statfs      = tagfs_statfs;
	tagfs_oper.flush       = tagfs_flush;
	tagfs_oper.release     = tagfs_release;
	tagfs_oper.fsync       = tagfs_fsync;
	tagfs_oper.setxattr    = tagfs_setxattr;
	tagfs_oper.getxattr    = tagfs_getxattr;
	tagfs_oper.listxattr   = tagfs_listxattr;
	tagfs_oper.removexattr = tagfs_removexattr;
	//tagfs_oper.exchange    = tagfs_exchange,
	//tagfs_oper.getxtimes   = tagfs_getxtimes,
	//tagfs_oper.setattr_x   = tagfs_setattr_x,
	//tagfs_oper.fsetattr_x  = tagfs_fsetattr_x,
	
	/*tagfs_oper.getattr = tagfs_getattr;
	tagfs_oper.readdir = tagfs_readdir;
	tagfs_oper.open = tagfs_open;
	tagfs_oper.read = tagfs_read;*/
	
	return fuse_main(argc - 1, argv, &tagfs_oper, NULL);
}
