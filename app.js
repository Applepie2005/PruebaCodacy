// Función para sanitizar entradas
function sanitizeInput(input) {
  if (typeof input !== 'string') return '';
  return input.replace(/[<>"'`]/g, '').trim();
}

// Función para validar nombre de Pokémon/Ability
function isValidSearchTerm(term) {
  const validPattern = /^[a-zA-Z0-9\- ]+$/;
  return validPattern.test(term) && term.length <= 100;
}

// Función segura para mostrar contenido
function safeSetInnerHTML(element, content) {
  if (!element || typeof content !== 'string') return;
  
  // Sanitizar el contenido antes de insertarlo
  const sanitizedContent = content
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;')
    .replace(/'/g, '&#x27;')
    .replace(/\//g, '&#x2F;');
  
  element.innerHTML = sanitizedContent;
}

// Función para limpiar resultados de forma segura
function clearResults() {
  const detailsContainer = document.getElementById('pokemon-details');
  const searchInput = document.getElementById('pokemon-name-input');
  
  if (detailsContainer) {
    detailsContainer.innerHTML = '';
  }
  
  if (searchInput) {
    searchInput.value = '';
  }
}

// Función segura para buscar Pokémon
async function searchPokemon(searchTerm, searchType = 'pokemon') {
  if (!isValidSearchTerm(searchTerm)) {
    throw new Error('Término de búsqueda inválido');
  }

  try {
    const response = await fetch(`https://pokeapi.co/api/v2/${searchType}/${searchTerm.toLowerCase()}`);
    
    if (!response.ok) {
      throw new Error(`Error en la búsqueda: ${response.status}`);
    }
    
    const data = await response.json();
    return data;
  } catch (error) {
    console.error('Error fetching Pokémon data:', error);
    throw error;
  }
}

// Función segura para mostrar resultados
function displayPokemonResults(data, searchType) {
  const container = document.getElementById('pokemon-details');
  if (!container) return;

  let html = '';
  
  if (searchType === 'pokemon') {
    html = `
      <div class="pokemon-card">
        <h2>${sanitizeInput(data.name)}</h2>
        <img src="${data.sprites.front_default}" alt="${sanitizeInput(data.name)}" />
        <p>Altura: ${data.height}</p>
        <p>Peso: ${data.weight}</p>
        <p>Tipos: ${data.types.map(type => sanitizeInput(type.type.name)).join(', ')}</p>
      </div>
    `;
  } else if (searchType === 'ability') {
    html = `
      <div class="ability-card">
        <h2>${sanitizeInput(data.name)}</h2>
        <p>${sanitizeInput(data.effect_entries.find(entry => entry.language.name === 'en')?.effect || 'No description available')}</p>
      </div>
    `;
  }

  container.innerHTML = html;
}

// Función para mostrar errores de forma segura
function displayError(message) {
  const container = document.getElementById('pokemon-details');
  if (!container) return;
  
  const safeMessage = sanitizeInput(message);
  container.innerHTML = `<div class="error">Error: ${safeMessage}</div>`;
}

// Event listeners seguros
document.addEventListener('DOMContentLoaded', function() {
  const form = document.getElementById('pokemon-form');
  const clearButton = document.getElementById('clear-btn');
  
  // Validación del formulario
  if (form) {
    form.addEventListener('submit', async function(event) {
      event.preventDefault();
      
      const searchInput = document.getElementById('pokemon-name-input');
      const searchTypeSelect = document.getElementById('pokemon-hability-select');
      
      if (!searchInput || !searchTypeSelect) return;
      
      const searchTerm = sanitizeInput(searchInput.value);
      const searchType = sanitizeInput(searchTypeSelect.value);
      
      if (!isValidSearchTerm(searchTerm)) {
        displayError('Por favor, ingresa un término de búsqueda válido (solo letras, números, espacios y guiones)');
        return;
      }
      
      try {
        const data = await searchPokemon(searchTerm, searchType);
        displayPokemonResults(data, searchType);
      } catch (error) {
        displayError(error.message || 'Error en la búsqueda');
      }
    });
  }
  
  // Botón limpiar
  if (clearButton) {
    clearButton.addEventListener('click', clearResults);
  }
});

// Exportar funciones para testing si es necesario
if (typeof module !== 'undefined' && module.exports) {
  module.exports = {
    sanitizeInput,
    isValidSearchTerm,
    searchPokemon,
    clearResults
  };
}