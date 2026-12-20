(() => {
  const API = window.FIXORA_API_BASE || 'http://localhost:8080';
  const TOKEN_KEY = 'fixora_admin_session_token';
  const $ = (s) => document.querySelector(s);
  const getToken = () => sessionStorage.getItem(TOKEN_KEY);
  async function request(path, options = {}) {
    const headers = new Headers(options.headers || {});
    if (options.body) headers.set('Content-Type', 'application/json');
    if (getToken()) headers.set('Authorization', `Bearer ${getToken()}`);
    let response;
    try { response = await fetch(API + path, { ...options, headers, mode: 'cors' }); }
    catch { throw new Error('Cannot connect to Fixora API. Make sure the backend is running on port 8080.'); }
    const data = await response.json().catch(() => ({}));
    if (!response.ok || data.status === 'error') throw new Error(data.message || `Request failed (${response.status}).`);
    return data;
  }
  const loginForm = $('#loginForm');
  if (loginForm) {
    if (getToken()) location.replace('dashboard.html');
    loginForm.addEventListener('submit', async (event) => {
      event.preventDefault();
      const button = $('#submitBtn'), message = $('#message');
      button.disabled = true; button.textContent = 'Signing in…'; message.textContent = '';
      try {
        const data = await request('/api/admin/login', { method: 'POST', body: JSON.stringify({ email: $('#email').value.trim(), password: $('#password').value }) });
        if (!data.token || !data.admin) throw new Error('The server response did not include an admin session.');
        sessionStorage.setItem(TOKEN_KEY, data.token);
        sessionStorage.setItem('fixora_admin_profile', JSON.stringify(data.admin));
        location.replace('dashboard.html');
      } catch (error) { message.textContent = error.message; }
      finally { button.disabled = false; button.innerHTML = 'Sign in to Admin <span>↗</span>'; }
    });
  }
  const dashboard = $('.dashboard-page');
  if (dashboard) {
    const profile = (() => { try { return JSON.parse(sessionStorage.getItem('fixora_admin_profile') || '{}'); } catch { return {}; } })();
    if (!getToken()) { location.replace('index.html'); return; }
    $('#adminName').textContent = profile.name || 'Administrator';
    $('#avatar').textContent = (profile.name || 'A').trim().charAt(0).toUpperCase();
    $('#welcomeTitle').textContent = `Welcome${profile.name ? ', ' + profile.name.split(' ')[0] : ' back'}.`;
    $('#todayLabel').textContent = new Intl.DateTimeFormat(undefined, { dateStyle: 'medium' }).format(new Date());
    const message = $('#dataMessage');
    async function loadStats() {
      message.textContent = 'Loading current database statistics…';
      $('#refreshBtn').disabled = true;
      try {
        // Verify the session first, then fetch statistics from the protected endpoint.
        await request('/api/admin/me');
        const data = await request('/api/admin/dashboard');
        const stats = data.dashboard || {};
        ['bookings', 'customers', 'technicians', 'services', 'payments'].forEach(key => {
          const value = Number(stats[key]);
          const node = document.querySelector(`[data-stat="${key}"]`);
          node.textContent = Number.isFinite(value) ? value.toLocaleString() : '—';
        });
        message.textContent = 'Statistics loaded successfully from the authenticated Fixora API and PostgreSQL.';
      } catch (error) {
        message.textContent = error.message;
        if (/session|unauthorized|login|required|invalid/i.test(error.message)) {
          sessionStorage.removeItem(TOKEN_KEY); sessionStorage.removeItem('fixora_admin_profile');
          setTimeout(() => location.replace('index.html'), 900);
        }
      } finally { $('#refreshBtn').disabled = false; }
    }
    $('#refreshBtn').addEventListener('click', loadStats);
    $('#logoutBtn').addEventListener('click', async () => {
      try { await request('/api/admin/logout', { method: 'POST' }); } catch (error) { console.warn('Logout request:', error.message); }
      sessionStorage.removeItem(TOKEN_KEY); sessionStorage.removeItem('fixora_admin_profile'); location.replace('index.html');
    });
    $('#menuBtn').addEventListener('click', () => $('#sidebar').classList.toggle('open'));
    loadStats();
  }
})();
