(() => {
  const API = window.FIXORA_API_BASE || 'http://localhost:8080';
  const TOKEN_KEY = 'fixora_admin_session_token';
  const PROFILE_KEY = 'fixora_admin_profile';

  function token() { return sessionStorage.getItem(TOKEN_KEY); }

  async function request(path, options = {}) {
    const headers = new Headers(options.headers || {});
    if (options.body) headers.set('Content-Type', 'application/json');
    if (token()) headers.set('Authorization', `Bearer ${token()}`);

    let response;
    try {
      response = await fetch(API + path, { ...options, headers, mode: 'cors' });
    } catch {
      throw new Error('Cannot connect to Fixora API. Make sure the backend is running and the API address is correct.');
    }

    const data = await response.json().catch(() => ({}));
    if (!response.ok || data.status === 'error') {
      const error = new Error(data.message || `Request failed (${response.status}).`);
      error.status = response.status;
      throw error;
    }
    return data;
  }

  function escapeHtml(value) {
    return String(value ?? '').replace(/[&<>"']/g, (char) => ({
      '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;'
    })[char]);
  }

  function statusClass(value) {
    return String(value || '').toLowerCase().replace(/[^a-z]+/g, '-').replace(/^-|-$/g, '') || 'unknown';
  }

  function dateLabel(value) {
    if (!value) return '—';
    const date = new Date(value);
    return Number.isNaN(date.getTime()) ? String(value) : new Intl.DateTimeFormat(undefined, { dateStyle: 'medium', timeStyle: value.includes(':') ? 'short' : undefined }).format(date);
  }

  function money(value) {
    const amount = Number(value || 0);
    return `৳${Number.isFinite(amount) ? amount.toLocaleString(undefined, { maximumFractionDigits: 2 }) : '0'}`;
  }

  function showToast(message) {
    const toast = document.querySelector('#toast');
    if (!toast) return;
    toast.textContent = message;
    toast.classList.add('show');
    window.setTimeout(() => toast.classList.remove('show'), 2600);
  }

  function clearSessionAndRedirect() {
    sessionStorage.removeItem(TOKEN_KEY);
    sessionStorage.removeItem(PROFILE_KEY);
    location.replace('index.html');
  }

  function handleAuthError(error) {
    if (error && (error.status === 401 || /session|unauthorized|login required|admin login/i.test(error.message || ''))) {
      clearSessionAndRedirect();
      return true;
    }
    return false;
  }

  function initShell() {
    if (!token()) {
      location.replace('index.html');
      return false;
    }

    let profile = {};
    try { profile = JSON.parse(sessionStorage.getItem(PROFILE_KEY) || '{}'); } catch { profile = {}; }
    const name = profile.name || 'Administrator';
    const nameNode = document.querySelector('#adminName');
    const avatarNode = document.querySelector('#avatar');
    const dateNode = document.querySelector('#todayLabel');
    if (nameNode) nameNode.textContent = name;
    if (avatarNode) avatarNode.textContent = name.trim().charAt(0).toUpperCase() || 'A';
    if (dateNode) dateNode.textContent = new Intl.DateTimeFormat(undefined, { dateStyle: 'medium' }).format(new Date());

    const menu = document.querySelector('#menuBtn');
    const sidebar = document.querySelector('#sidebar');
    if (menu && sidebar) menu.addEventListener('click', () => sidebar.classList.toggle('open'));

    const logout = document.querySelector('#logoutBtn');
    if (logout) logout.addEventListener('click', async () => {
      try { await request('/api/admin/logout', { method: 'POST' }); }
      catch (error) { console.warn('Logout request:', error.message); }
      clearSessionAndRedirect();
    });
    return true;
  }

  window.FixoraAdmin = { request, escapeHtml, statusClass, dateLabel, money, showToast, handleAuthError, initShell };
})();
