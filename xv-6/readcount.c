#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fcntl.h"

int
main(int argc, char *argv[])
{
  char buf[100];
  int fd;
  int before, after;
  int n;

  before = getreadcount();
  printf("Initial readcount: %d\n", before);

  fd = open("README", O_RDONLY);
  if(fd < 0){
    printf("open README failed\n");
    exit(1);
  }

  n = read(fd, buf, 100);
  if(n < 0) {
    printf("read failed\n");
  } else {
    
    printf("Read %d bytes from README\n", n);
  }
  close(fd);

  after = getreadcount();
  printf("After reading %d bytes, readcount: %d\n", n, after);

  exit(0);
}
