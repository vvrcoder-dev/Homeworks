#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include <math.h>
#include "lodepng.h"

// принимаем на вход: имя файла, указатели на int для хранения прочитанной ширины и высоты картинки
// возвращаем указатель на выделенную память для хранения картинки
// Если память выделить не смогли, отдаем нулевой указатель и пишем сообщение об ошибке
unsigned char* load_png(const char* filename, unsigned int* width, unsigned int* height)
{
  unsigned char* image = NULL;
  int error = lodepng_decode32_file(&image, width, height, filename);
  if(error != 0) {
    printf("error %u: %s\n", error, lodepng_error_text(error));
  }
  return (image);
}

// принимаем на вход: имя файла для записи, указатель на массив пикселей,  ширину и высоту картинки
// Если преобразовать массив в картинку или сохранить не смогли,  пишем сообщение об ошибке
void write_png(const char* filename, const unsigned char* image, unsigned width, unsigned height)
{
  unsigned char* png;
  long unsigned int pngsize;
  int error = lodepng_encode32(&png, &pngsize, image, width, height);
  if(error == 0) {
    lodepng_save_file(png, pngsize, filename);
  } else {
    printf("error %u: %s\n", error, lodepng_error_text(error));
  }
  free(png);
}


// вариант огрубления серого цвета в ЧБ
void contrast(unsigned char *col, int bw_size)
{
  int i;
  for(i=0; i < bw_size; i++)
  {
    if(col[i] < 55)
      col[i] = 0;
    if(col[i] > 195)
      col[i] = 255;
  }
  return;
}

// Гауссово размыттие
void Gauss_blur(unsigned char *col, unsigned char *blr_pic, int width, int height)
{
  int i, j;
  for(i=1; i < height-1; i++)
    for(j=1; j < width-1; j++)
    {
      blr_pic[width*i+j] = 0.084*col[width*i+j] + 0.084*col[width*(i+1)+j] + 0.084*col[width*(i-1)+j];
      blr_pic[width*i+j] = blr_pic[width*i+j] + 0.084*col[width*i+(j+1)] + 0.084*col[width*i+(j-1)];
      blr_pic[width*i+j] = blr_pic[width*i+j] + 0.063*col[width*(i+1)+(j+1)] + 0.063*col[width*(i+1)+(j-1)];
      blr_pic[width*i+j] = blr_pic[width*i+j] + 0.063*col[width*(i-1)+(j+1)] + 0.063*col[width*(i-1)+(j-1)];
    }
    return;
}

//  Место для экспериментов
void color(unsigned char *blr_pic, unsigned char *res, int size)
{
  int i;
  for(i=1;i<size;i++)
  {
    res[i*4]=40+blr_pic[i]+0.35*blr_pic[i-1];
    res[i*4+1]=65+blr_pic[i];
    res[i*4+2]=170+blr_pic[i];
    res[i*4+3]=255;
  }
  return;
}

// ---

void rgba_convert(unsigned char* col, unsigned char* pic, int size) {
  for (int i = 0; i < size; i++) {
    pic[i*4] = col[i];
    pic[i*4+1] = col[i];
    pic[i*4+2] = col[i];
    pic[i*4+3] = 255;
  }
}

void binarize(unsigned char* pic, int size, unsigned char k) {
  for (int i = 0; i < size; i++) {
    pic[i] = (pic[i] >= k) ? 255 : 0;
  }
}

int main()
{
  const char* filename = "pic.png";
  unsigned int width, height;

  // Прочитали картинку
  unsigned char* picture = load_png(filename, &width, &height);
  if (picture == NULL)
  {
    printf("Problem reading picture from the file %s. Error.\n", filename);
    return -1;
  }

  // Размер
  unsigned int size = width * height;

  // Массив яркости
  unsigned char *arr = malloc(sizeof(unsigned char) * size);

  // Вычисляем примерную яркость и записываем в массив
  for (size_t i = 0; i < size; ++i) {
    arr[i] = (unsigned char) ((picture[i * 4] * 299 + picture[i * 4 + 1] * 587 + picture[i * 4 + 2] * 114) / 1000);
  }

  // Если яркость больше порога, то делаем 255, иначе 0
  binarize(arr, size, 75);

  // --- Посмотрим как это выглядит ---
  // unsigned char *res = malloc(sizeof(unsigned char) * (size << 2));
  // rgba_convert(arr, res, size);
  // write_png("binary.png", res, width, height);
  // free(res);
  // --- Посмотрели ---

  // BFS
  char *vis = (char *) malloc(size * sizeof(char)); // посещённые

  float ms = 3;
  int res = 0;

  int dx[8] = {0, 1, 0, -1, 1, 1, -1, -1};
  int dy[8] = {-1, 0, 1, 0, 1, -1, 1, -1};

  for (int y = 0; y < (int) height; ++y) {
    for (int x = 0; x < (int) width; ++x) {
      int idx = y * width + x;
      if (arr[idx] == 255 && !vis[idx]) {
        // нашли белую точку
        int *qx = (int *) malloc(size * sizeof(int));
        int *qy = (int *) malloc(size * sizeof(int));
        int l = 0, r = 0;

        qx[r] = x; qy[r] = y; r++;
        vis[idx] = 1;
        int c = 1;

        while (l < r) {
          int cx = qx[l];
          int cy = qy[l];
          l++;

          for (int d = 0; d < 8; ++d) {
            int nx = cx + dx[d];
            int ny = cy + dy[d];
            if (nx >= 0 && nx < (int) width && ny >= 0 && ny < (int) height) {
              int nidx = ny * width + nx;
              if (arr[nidx] == 255 && !vis[nidx]) {
                vis[nidx] = 1;
                qx[r] = nx; qy[r] = ny; r++;
                c++;
              }
            }
          }
        }

        free(qx);
        free(qy);

        if (c <= ms) { // Проверка на количество пикселей
          res++;
        }
      }
    }
  }

  // Получилось танкеров
  printf("%d\n", res);

  // Освобождаем память
  free(vis);
  free(picture);
  free(arr);

  return 0;
}



























