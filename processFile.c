#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>



void processFile(const char *file, int max){
        int line = 0;
        char *buffer = NULL;
        size_t buffer_size = 0;
	ssize_t lineLength = 0;
	int activeProcesses = 0; 

	//reading the file provided and error checking
        FILE *fp = fopen(file, "r");
        if(fp == NULL){
                printf("Error: Cannot open file");
                exit(1);
	}
	//going through everyline in the file and keeping track of how many lines there are
	//and reading and keeping track of all the information on each line and  also
	//removes the \n at the end of the line 
        while((lineLength=getline(&buffer, &buffer_size, fp)) != -1){
                line++;
		if(lineLength > 0 && buffer[lineLength-1] == '\n'){
			buffer[lineLength-1] = '\0';
		}	
                char *filename = buffer;
                char *url = NULL;
                char *optionalMax = 0;
	//going through the line and once it reads a space it assigns what it just read to its respective variable
	//with the first command being the file name then reading until it finds the first space and makes the second one the 
	//url and the following the optional maximum number of seconds for the download
		int space = 0; 

                for(int i = 0; buffer[i] != '\0'; i++){
                        if(buffer[i] == ' '){
                                buffer[i] = '\0';
                                space++;
                        
                        	if(space == 1){
                                	url = &buffer[i+1];
                        	}else if(space == 2){
                                	optionalMax = &buffer[i + 1];
                                	break;
                        	}
			}
                }
	//makes sure that its not going over the limit of max amount of processes that can be running at a time
                while (activeProcesses >= max){
			if(wait(NULL) > 0){
				activeProcesses--;
			}
		}
		//creating the processes
		pid_t pid = fork();
		if(pid<0){
			perror("Fork failed");
			free(buffer);
			fclose(fp);
			exit(1);
		}
		if(pid == 0){
			if(optionalMax != NULL){
			//child process running the program when the optional max seconds is provided 
				execlp("curl", "curl", "-m", optionalMax, "-o", filename, "-s", url, NULL);
			}else{
			//what the child process runs when the optional max seconds are not provided
				execlp("curl", "curl", "-o", filename, "-s", url, NULL); 
			}
			perror("execlp");
			free(buffer);
			exit(1);
		}else{
		//the parent process
		printf("process %d processing line #%d\n", pid, line);
		activeProcesses++;
		}


        }
	while(activeProcesses > 0){
		if(wait(NULL) > 0){
			activeProcesses--;
		}
	}
	free(buffer);
	fclose(fp);

}


int main(int argc, char *argv[]){
        if(argc != 3){
                printf("Error: Not the correct amount of arguments");
                exit(1);
        }
	//making the first argument the file 
        char *file = argv[1];
	//making the second argument the max number of processes that can be running at a time
        char *endptr;
        int max = strtol(argv[2], &endptr, 10);
	if(max <= 0){
		printf("Error: Invalid number for maximum processes to be running");
		exit(1);
	}
        processFile(file, max);
	return 0; 

}
