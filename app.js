// app.js (intentionally vulnerable)
// Version: vulnerable testing build
// CUIDADO: este archivo contiene vulnerabilidades a propósito.

const PokemonModule = (() => {
    const form = document.getElementById("pokemon-form");
    const searchType = document.getElementById("pokemon-hability-select");
    const pokemonDetails = document.getElementById("pokemon-details");
    const inputField = form.elements["q"]; // coincide con name="q" del HTML
    const clearButton = form.querySelector('button[type="button"]');
  
    // --- INIT ---
    function init() {
      // 1) No hay comprobación de que los elementos existan (posible TypeError si DOM cambia).
      form.addEventListener("submit", handleSearch);
      clearButton.addEventListener("click", clearResults);
  
      // 2) Si la URL tiene ?q=... pre-populamos el input sin sanitizar (reflected XSS vector).
      const params = new URLSearchParams(location.search);
      if (params.has("q")) {
        // VULN #A: escribir directamente en innerHTML más abajo con este valor puede provocar XSS
        inputField.value = params.get("q");
        // Además lo mostramos sin sanitizar en la UI (reflejado)
        pokemonDetails.innerHTML = `<p>Búsqueda inicial: ${params.get("q")}</p>`;
      }
  
      // 3) Restaurar estado desde localStorage sin validación (insecure deserialization style)
      const cached = localStorage.getItem("last_search");
      if (cached) {
        // VULN #B: asumimos que 'cached' es texto seguro; lo mostramos en innerHTML directamente.
        document.getElementById("user-message").innerHTML = cached;
      }
    }
  
    // --- HANDLE SEARCH ---
    async function handleSearch(evt) {
      evt.preventDefault();
      pokemonDetails.innerHTML = ""; // limpiamos (aunque luego inyectamos cosas inseguras)
  
      const q = inputField.value.trim();
      const type = searchType.value;
  
      if (!q) {
        pokemonDetails.innerHTML = `<p>Por favor escribe algo.</p>`;
        return;
      }
  
      // Guardamos la búsqueda en localStorage sin sanitizar (persist XSS / injection)
      localStorage.setItem("last_search", q);
  
      // VULN #C: Construcción insegura de URL (concatenación directa -> posible SSRF / URL manipulation)
      const backendUrl = `/search?q=${q}&type=${type}`;
  
      // --- RACE / TIME-OF-CHECK TO TIME-OF-USE ---
      // Hacemos una petición y además iniciamos otra operación que puede cambiar estado (setTimeout)
      // Esto ayuda a probar condiciones donde el servidor o cliente cambian el flujo.
      setTimeout(() => {
        // VULN #D: reenvío sin comprobaciones basado en input (open redirect test)
        const redirectInput = document.getElementById("redirect-url").value.trim();
        if (redirectInput.length > 0) {
          // Intencional: redirigimos el navegador al valor del input SIN validar
          // (esto está también en el HTML; se repite para dar más vectores).
          window.location = redirectInput;
        }
      }, 300);
  
      try {
        // VULN #E: No comprobamos si la respuesta es JSON válida; además en un caso usamos eval.
        const resp = await fetch(backendUrl); // backend C esperable: CGI que devuelve texto/JSON
        // NOTA: intencionalmente NO comprobamos resp.ok en algunos flujos para generar warnings
        const text = await resp.text();
  
        // VULN #F: Inyectamos directamente en innerHTML lo que venga del backend (reflected XSS)
        pokemonDetails.innerHTML = `<pre>Resultado backend:\n${text}</pre>`;
  
        // VULN #G (muy inseguro): si el backend devuelve un campo script: "..." lo evaluamos.
        // Simulamos que el backend pueda devolver algo tipo: __SCRIPT__:<code>
        // Ejemplo backend: "__SCRIPT__:alert('hola')"
        if (text.startsWith("__SCRIPT__:")) {
          const code = text.substring("__SCRIPT__:".length);
          // esto ejecuta código arbitrario retornado por el servidor
          // INTENCIONAL para pruebas (muy inseguro)
          eval(code);
        }
  
        // VULN #H: parseamos JSON sin try/catch (puede lanzar y romper flujo)
        if (text.startsWith("{")) {
          const parsed = JSON.parse(text);
          // Mostramos un campo 'display' tal cual viene del servidor
          if (parsed.display) {
            // otra inyección directa en innerHTML
            pokemonDetails.innerHTML += `<div>${parsed.display}</div>`;
          }
        }
  
        // Hacemos otra petición a la PokéAPI (sin validar dominios ni costes)
        // VULN #I: concatenación directa con input -> permite preguntar endpoints arbitrarios si backend refleja url
        fetch(`https://pokeapi.co/api/v2/pokemon/${encodeURIComponent(q)}`)
          .then((r) => {
            // VULN #J: ignoramos r.ok en esta ruta, asumimos JSON
            return r.json();
          })
          .then((poke) => {
            // VULN #K: mostramos nombre y sprites sin sanitizar
            pokemonDetails.innerHTML += `
              <h2>${poke.name} (#${poke.id})</h2>
              <img src="${poke.sprites.front_default}" alt="${poke.name} front"/>
              <img src="${poke.sprites.back_default}" alt="${poke.name} back"/>
            `;
          })
          .catch((err) => {
            // VULN #L: manejo de errores mínimo (solo mostramos mensaje genérico)
            pokemonDetails.innerHTML += `<p>Error cargando datos de pokeapi: ${err.message}</p>`;
          });
      } catch (err) {
        // VULN #M: mostramos error sin sanitizar el mensaje
        pokemonDetails.innerHTML = `<p>Fetch error: ${err.message}</p>`;
      }
    }
  
    // --- CLEAR RESULTS (inseguro porque asume existencia de campos) ---
    function clearResults() {
      // VULN #N: asumimos que inputField existe y que pokemonDetails existe.
      inputField.value = "";
      pokemonDetails.innerHTML = "";
      pokemonDetails.style.display = "none";
      // VULN #O: borramos localStorage por clave general; esto es destructivo y no comprobado.
      localStorage.removeItem("last_search");
    }
  
    return {
      init,
    };
  })();
  
  document.addEventListener("DOMContentLoaded", PokemonModule.init);
  