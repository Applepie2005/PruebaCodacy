# Backend vulnerable CGI: mapa de vulnerabilidades (para Coverity)

Este README lista las vulnerabilidades intencionales incluidas en `search.c`, con explicaciones y cómo reproducirlas.

## 1. Buffer overflow (high)
- **Dónde:** función `handle_request`, la línea `strcpy(namebuf, q);`
- **Qué hace:** copia sin comprobar longitud de `q` a `namebuf[64]`.
- **Cómo probar:** enviar `q` muy largo en QUERY_STRING. Ej: `?q=` + 5000 'A'.
- **Qué detectará Coverity:** uso de `strcpy` a buffer de tamaño fijo; posible overflow.

## 2. Use-after-free & Double-free (high)
- **Dónde:** `handle_request`:
  - `char *temp = malloc(128); ... free(temp); printf(... temp[0] ...); free(temp);`
- **Qué hace:** se libera `temp` y luego se accede a su contenido y se libera de nuevo.
- **Cómo probar:** ejecutar CGI con `q` cualquiera; las rutas siempre desencadenan esta lógica.
- **Qué detectará Coverity:** use-after-free y double-free.

## 3. Ignored return / NULL deref (medium)
- **Dónde:** `get_query_string` (strdup), `bigbuf = malloc(alloc_size)` — se procede incluso si `bigbuf==NULL`.
- **Qué hace:** en caso de OOM, el código continúa y potencialmente usa punteros NULL.
- **Cómo probar:** Forzar condiciones de memoria si posible o analizar estáticamente para que Coverity reporte que se usa sin chequear.

## 4. Integer overflow (medium)
- **Dónde:** `size_t alloc_size = qlen + 1024 * 1024 * 1024;`
- **Qué hace:** en arquitecturas 32-bit puede desbordar size_t y originar asignaciones erróneas.
- **Cómo probar:** análisis estático y/o compilar en 32-bit target.

## 5. Resource leak (files) (medium)
- **Dónde:** múltiples: fopen of `/tmp/vuln_leak.txt` en `handle_request` sin `fclose`.
- **Qué hace:** abre archivo y no cierra -> leak de file descriptor.
- **Cómo probar:** ejecutar varias veces y observar FD acumulados.

## 6. Unsafe formatting (sprintf) (medium)
- **Dónde:** `sprintf(displaybuf, "Displaying: %s (len=%zu)", namebuf, qlen);`
- **Qué hace:** uso de `sprintf` en buffer fijo sin comprobaciones.
- **Qué detectará Coverity:** uso inseguro de sprintf.

## 7. Returning pointer to stack / use of local buffer after scope (info)
- **Dónde:** creación de `stackbuf` y luego `strdup(stackbuf)`; not exactly returning stack pointer but pattern of misuse showcased.
- **Qué hace:** el patrón muestra trabajo con buffers locales que podrían derivar en errores; además se olvida de liberar `leaky` en una rama.
- **Cómo probar:** análisis estático.

## 8. Race condition (high)
- **Dónde:** `spawn_race_thread()` crea thread que incrementa `global_counter` sin mutex.
- **Qué hace:** data race, posible report por herramientas que detectan concurrencia.
- **Cómo probar:** acceder al CGI en paralelo o analizar estáticamente.

## 9. Misc: ignored return values (fopen, fprintf)
- **Dónde:** múltiples llamadas a `fopen`, `fprintf`, `strcpy`, `snprintf` retornos no comprobados.
- **Qué hace:** aumenta probabilidades de ser detectadas como defectos (unchecked return).

---

### Recomendación para uso con Coverity
- Ejecuta: `cov-build --dir cov-int make`
- Luego: `cov-analyze --dir cov-int`
- Revisa los defectos reportados y usa el README para mapear la intención.
