#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define DEVICE_PATH "/dev/andor-controller"
#define BUTTON_KEY_CODE BTN_MODE

int is_steam_running() {
  FILE *fp = popen("pgrep -x steam", "r");
  if (fp == NULL)
    return 0;

  char buf[16];
  int running = 0;
  if (fgets(buf, sizeof(buf), fp) != NULL) {
    running = 1;
  }
  pclose(fp);
  return running;
}

int main() {
  struct input_event ev;
  int fd = open(DEVICE_PATH, O_RDONLY);
  if (fd < 0) {
    perror("Не удалось открыть устройство");
    return 1;
  }

  printf("Слушаем события с %s\n", DEVICE_PATH);

  while (1) {
    ssize_t n = read(fd, &ev, sizeof(struct input_event));
    if (n == (ssize_t)-1) {
      if (errno == EINTR)
        continue;
      perror("Ошибка чтения события");
      break;
    } else if (n != sizeof(struct input_event)) {
      fprintf(stderr, "Неполное чтение события\n");
      break;
    }

    if (ev.type == EV_KEY && ev.value == 1) { // 1 = нажата
      printf("Нажата кнопка: %d\n", ev.code);

      if (ev.code == BUTTON_KEY_CODE && !is_steam_running()) {
        printf("Запускаем Steam...\n");
        pid_t pid = fork();
        if (pid == 0) {
          execlp("systemd-run", "systemd-run", "--user", "--scope", "hyprctl",
                 "dispatch", "workspace", "10", NULL);
          perror("Failed to switch workspace");
          exit(1);
        }
        waitpid(pid, NULL, 0); // ждем завершения

        pid = fork();
        if (pid == 0) {
          execlp("systemd-run", "systemd-run", "--user", "--scope", "steam",
                 "-bigpicture", NULL);
          perror("Failed to start Steam");
          exit(1);
        } else if (pid > 0) {
          while (is_steam_running()) {
            sleep(1);
          }
          printf("Steam закрыт, продолжаем слушать\n");
        } else {
          perror("fork failed");
        }
      }
    }
  }

  close(fd);
  return 0;
}
