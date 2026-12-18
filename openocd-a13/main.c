volatile unsigned int contador;

int main(void)
{
    contador = 0;

    for (;;) {
        contador++;
    }
}