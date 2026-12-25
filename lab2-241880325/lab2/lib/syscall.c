#include "../kernel/include/common/stdarg.h"

// System Call Numbers
#define SYS_WRITE 0
#define SYS_NOW 2
#define SYS_ZERO_TIME_TICKS 3
#define SYS_GET_TIME_TICKS 4
#define MAX_BUFFER_SIZE 256

int syscall(int num, unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5);

// TODO 1: 实现 now() 函数
// - 参数为小时/分钟/秒的指针
void now(int *hh, int *mm, int *ss){
	// TODO: 在此实现 now 函数
	syscall(SYS_NOW, (unsigned int)hh, (unsigned int)mm, (unsigned int)ss, 0, 0);
}

void zeroTimeTicks() {
	syscall(SYS_ZERO_TIME_TICKS, 0, 0, 0, 0, 0);
}

int getTimeTicks() {
	return syscall(SYS_GET_TIME_TICKS, 0, 0, 0, 0, 0);
}

// TODO 2: 实现 sleep() 函数
void sleep(int second) {
	for (int i = 0; i < second; i++) {
        int start = getTimeTicks();
        while (getTimeTicks() - start < 100) {
        }
    }
}

static int dec2Str(int n, char *buf, int count, int w) {
	char s[16];
	int i = 0, neg = n < 0;
	if (neg) n = -n;
	do { s[i++] = (n % 10) + '0'; n /= 10; } while (n > 0);
	if (neg) s[i++] = '-';
	while (i < w) s[i++] = '0';
	while (i > 0) {
		buf[count++] = s[--i];
		if (count == MAX_BUFFER_SIZE) {
			syscall(SYS_WRITE, (unsigned int)buf, (unsigned int)MAX_BUFFER_SIZE, 0, 0, 0);
			count = 0;
		}
	}
	return count;
}

// TODO 3: 实现 printf() 函数
void printf(const char *format,...){
	// TODO: 在此实现 printf 函数
    	char buffer[MAX_BUFFER_SIZE];
   	int idx = 0;
    
    	va_list args;
    	va_start(args, format);
    
    	for (const char *p = format; *p && idx < MAX_BUFFER_SIZE - 16; p++) {
    		if (*p == '%') {
            		p++;
            		int width = 0;
            		while (*p >= '0' && *p <= '9') {
            	    		width = width * 10 + (*p - '0');
                		p++;
            		}
            
            		switch (*p) {
                		case 'd': {
                    			int n = va_arg(args, int);
                    			idx = dec2Str(n, buffer, idx, width);
                    			break;
                		}
                	case 's': {
                    		char *s = va_arg(args, char*);
                    		while (*s && idx < MAX_BUFFER_SIZE - 1) {
                        		buffer[idx++] = *s++;
                    		}
                    		break;
                	}
                	case 'c': {
                    		char c = (char)va_arg(args, int);
                    		buffer[idx++] = c;
                    		break;
                	}
                	case '%':
                    		buffer[idx++] = '%';
                    		break;
                	default:
                    		buffer[idx++] = '%';
                    		buffer[idx++] = *p;
                    		break;
            	}
        } else {
            	buffer[idx++] = *p;
        }
    }
    
    va_end(args);
    
    if (idx > 0) {
        syscall(SYS_WRITE, (unsigned int)buffer, (unsigned int)idx, 0, 0, 0);
    }
}
