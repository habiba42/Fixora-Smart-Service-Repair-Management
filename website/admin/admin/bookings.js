(() => {
  const API = window.FIXORA_API_BASE || 'http://localhost:8080';
  const TOKEN_KEY = 'fixora_admin_session_token';
  const $ = (selector) => document.querySelector(selector);
  const token = () => sessionStorage.getItem(TOKEN_KEY);
  let bookings = [];
  let technicians = [];
  let selectedBooking = null;

  async function request(path, options = {}) {
    const headers = new Headers(options.headers || {});
    if (options.body) headers.set('Content-Type', 'application/json');
    if (token()) headers.set('Authorization', `Bearer ${token()}`);
    let response;
    try {
      response = await fetch(API + path, { ...options, headers, mode: 'cors' });
    } catch {
      throw new Error('Cannot connect to Fixora API. Make sure the backend is running on port 8080.');
    }
    const data = await response.json().catch(() => ({}));
    if (!response.ok || data.status === 'error') {
      const error = new Error(data.message || `Request failed (${response.status}).`);
      error.status = response.status;
      throw error;
    }
    return data;
  }

  function showToast(message) {
    const toast = $('#toast');
    toast.textContent = message;
    toast.classList.add('show');
    window.setTimeout(() => toast.classList.remove('show'), 2600);
  }

  function escapeHtml(value) {
    return String(value ?? '').replace(/[&<>"']/g, (char) => ({
      '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;'
    })[char]);
  }

  function dateLabel(value) {
    if (!value) return '—';
    const date = new Date(`${value}T00:00:00`);
    return Number.isNaN(date.getTime()) ? value : new Intl.DateTimeFormat(undefined, { dateStyle: 'medium' }).format(date);
  }

  function statusClass(status) {
    return String(status || '').toLowerCase().replace(/[^a-z]+/g, '-').replace(/^-|-$/g, '') || 'unknown';
  }

  function updateSummary() {
    $('#countAll').textContent = bookings.length;
    $('#countPending').textContent = bookings.filter(b => b.status === 'Pending').length;
    $('#countProgress').textContent = bookings.filter(b => b.status === 'In Progress').length;
    $('#countCompleted').textContent = bookings.filter(b => b.status === 'Completed').length;
    $('#countCancelled').textContent = bookings.filter(b => b.status === 'Cancelled').length;
  }

  function filteredBookings() {
    const query = $('#searchInput').value.trim().toLowerCase();
    const status = $('#statusFilter').value;
    return bookings.filter((b) => {
      const matchesStatus = status === 'all' || b.status === status;
      const haystack = [b.booking_id, b.customer_name, b.customer_phone, b.service_name,
        b.technician_name, b.address, b.problem, b.booking_date].join(' ').toLowerCase();
      return matchesStatus && (!query || haystack.includes(query));
    });
  }

  function renderBookings() {
    const rows = filteredBookings();
    $('#bookingRows').innerHTML = rows.map((b) => `
      <tr>
        <td><strong class="booking-id">#${escapeHtml(b.booking_id)}</strong><small>${escapeHtml(b.problem || 'Service request')}</small></td>
        <td><strong>${escapeHtml(b.customer_name || 'Customer')}</strong><small>${escapeHtml(b.customer_phone || b.customer_email || '')}</small></td>
        <td><strong>${escapeHtml(b.service_name || '—')}</strong><small>৳${Number(b.base_price || 0).toLocaleString()}</small></td>
        <td>${escapeHtml(b.technician_name || 'Unassigned')}</td>
        <td>${escapeHtml(dateLabel(b.booking_date))}</td>
        <td><span class="status-pill status-${statusClass(b.status)}">${escapeHtml(b.status)}</span></td>
        <td><span class="payment-label ${String(b.payment_status).toLowerCase() === 'successful' ? 'payment-paid' : ''}">${escapeHtml(b.payment_status || 'Not paid')}</span></td>
        <td><button class="table-action" type="button" data-manage="${Number(b.booking_id)}">Manage</button></td>
      </tr>`).join('');
    $('#tableWrap').hidden = rows.length === 0;
    $('#emptyState').hidden = rows.length !== 0;
    if (bookings.length && rows.length === 0) $('#bookingMessage').textContent = '';
  }

  function renderTechnicianOptions(selectedId) {
    const select = $('#editTechnician');
    select.innerHTML = '<option value="0">Unassigned</option>' + technicians.map(t =>
      `<option value="${Number(t.technician_id)}">${escapeHtml(t.name)} · ${Number(t.rating || 0).toFixed(1)}★ · ${Number(t.active_jobs || 0)} active jobs</option>`
    ).join('');
    select.value = String(selectedId || 0);
  }

  function openManage(bookingId) {
    selectedBooking = bookings.find(b => Number(b.booking_id) === Number(bookingId));
    if (!selectedBooking) return;
    const b = selectedBooking;
    $('#modalTitle').textContent = `Booking #${b.booking_id}`;
    $('#modalMeta').innerHTML = `<span class="status-pill status-${statusClass(b.status)}">${escapeHtml(b.status)}</span><span>${escapeHtml(dateLabel(b.booking_date))}</span>`;
    $('#modalDetails').innerHTML = [
      ['Customer', b.customer_name], ['Phone', b.customer_phone || '—'],
      ['Email', b.customer_email || '—'], ['Service', b.service_name],
      ['Problem', b.problem || '—'], ['Address', b.address || '—'],
      ['Payment', b.payment_status || 'Not paid'], ['Payment method', b.payment_method || '—']
    ].map(([label, value]) => `<div class="detail-item"><small>${escapeHtml(label)}</small><strong>${escapeHtml(value)}</strong></div>`).join('');
    $('#editStatus').value = b.status || 'Pending';
    renderTechnicianOptions(b.technician_id);
    $('#modalMessage').textContent = '';
    $('#manageModal').hidden = false;
    document.body.classList.add('modal-open');
  }

  function closeManage() {
    $('#manageModal').hidden = true;
    document.body.classList.remove('modal-open');
    selectedBooking = null;
  }

  async function loadBookings() {
    $('#bookingMessage').textContent = 'Loading bookings from PostgreSQL…';
    $('#refreshBtn').disabled = true;
    try {
      await request('/api/admin/me');
      const [bookingData, technicianData] = await Promise.all([
        request('/api/admin/bookings'), request('/api/admin/technicians')
      ]);
      bookings = Array.isArray(bookingData.bookings) ? bookingData.bookings : [];
      technicians = Array.isArray(technicianData.technicians) ? technicianData.technicians : [];
      updateSummary();
      renderBookings();
      $('#bookingMessage').textContent = bookings.length
        ? `Showing ${bookings.length} booking record${bookings.length === 1 ? '' : 's'} from PostgreSQL.`
        : 'There are currently no booking records in the database.';
      $('#emptyState').hidden = bookings.length !== 0;
    } catch (error) {
      $('#bookingMessage').textContent = error.message;
      $('#tableWrap').hidden = true;
      if (error.status === 401 || /session|unauthorized|login required/i.test(error.message)) {
        sessionStorage.removeItem(TOKEN_KEY);
        sessionStorage.removeItem('fixora_admin_profile');
        location.replace('index.html');
      }
    } finally {
      $('#refreshBtn').disabled = false;
    }
  }

  async function saveBooking(event) {
    event.preventDefault();
    if (!selectedBooking) return;
    const button = $('#saveBooking');
    button.disabled = true;
    button.textContent = 'Saving…';
    $('#modalMessage').textContent = '';
    try {
      const data = await request('/api/admin/bookings/update', {
        method: 'POST',
        body: JSON.stringify({
          booking_id: Number(selectedBooking.booking_id),
          status: $('#editStatus').value,
          technician_id: Number($('#editTechnician').value)
        })
      });
      closeManage();
      showToast(data.message || 'Booking updated successfully.');
      await loadBookings();
    } catch (error) {
      $('#modalMessage').textContent = error.message;
    } finally {
      button.disabled = false;
      button.textContent = 'Save changes';
    }
  }

  if (!token()) { location.replace('index.html'); return; }
  const profile = (() => { try { return JSON.parse(sessionStorage.getItem('fixora_admin_profile') || '{}'); } catch { return {}; } })();
  $('#adminName').textContent = profile.name || 'Administrator';
  $('#avatar').textContent = (profile.name || 'A').trim().charAt(0).toUpperCase();
  $('#todayLabel').textContent = new Intl.DateTimeFormat(undefined, { dateStyle: 'medium' }).format(new Date());

  $('#refreshBtn').addEventListener('click', loadBookings);
  $('#searchInput').addEventListener('input', renderBookings);
  $('#statusFilter').addEventListener('change', renderBookings);
  $('#bookingRows').addEventListener('click', (event) => {
    const button = event.target.closest('[data-manage]');
    if (button) openManage(button.dataset.manage);
  });
  $('#manageForm').addEventListener('submit', saveBooking);
  $('#closeModal').addEventListener('click', closeManage);
  $('#cancelModal').addEventListener('click', closeManage);
  $('#manageModal').addEventListener('click', (event) => { if (event.target === $('#manageModal')) closeManage(); });
  $('#menuBtn').addEventListener('click', () => $('#sidebar').classList.toggle('open'));
  $('#logoutBtn').addEventListener('click', async () => {
    try { await request('/api/admin/logout', { method: 'POST' }); } catch (error) { console.warn('Logout request:', error.message); }
    sessionStorage.removeItem(TOKEN_KEY);
    sessionStorage.removeItem('fixora_admin_profile');
    location.replace('index.html');
  });
  loadBookings();
})();
