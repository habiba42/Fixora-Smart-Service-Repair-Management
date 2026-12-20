(() => {
  const A = window.FixoraAdmin;
  const $ = (selector) => document.querySelector(selector);
  let customers = [];
  let selectedId = null;

  function filtered() {
    const query = $('#searchInput').value.trim().toLowerCase();
    return customers.filter((c) => [c.customer_id, c.name, c.email, c.phone].join(' ').toLowerCase().includes(query));
  }

  function updateSummary() {
    $('#sumTotal').textContent = customers.length.toLocaleString();
    $('#sumPhone').textContent = customers.filter(c => String(c.phone || '').trim()).length.toLocaleString();
    $('#sumBooked').textContent = customers.filter(c => Number(c.booking_count || 0) > 0).length.toLocaleString();
    $('#sumUnbooked').textContent = customers.filter(c => Number(c.booking_count || 0) === 0).length.toLocaleString();
  }

  function render() {
    const rows = filtered();
    $('#moduleRows').innerHTML = rows.map(c => `
      <tr>
        <td><strong>#${A.escapeHtml(c.customer_id)} · ${A.escapeHtml(c.name || 'Customer')}</strong><small>${A.escapeHtml(c.email || '')}</small></td>
        <td>${A.escapeHtml(c.phone || '—')}</td>
        <td>${Number(c.booking_count || 0).toLocaleString()}</td>
        <td><button class="module-action" type="button" data-edit="${Number(c.customer_id)}">Edit</button></td>
      </tr>`).join('');
    $('#tableWrap').hidden = rows.length === 0;
    $('#emptyState').hidden = rows.length !== 0;
  }

  function openModal(customer = null) {
    selectedId = customer ? Number(customer.customer_id) : null;
    $('#modalTitle').textContent = customer ? `Edit customer #${customer.customer_id}` : 'Add customer';
    $('#customerName').value = customer?.name || '';
    $('#customerEmail').value = customer?.email || '';
    $('#customerPhone').value = customer?.phone || '';
    $('#customerPassword').value = '';
    $('#customerPassword').required = !customer;
    $('#passwordHint').textContent = customer ? '(leave blank to keep current password)' : '(required for a new account)';
    $('#modalMessage').textContent = '';
    $('#saveBtn').textContent = customer ? 'Save changes' : 'Create customer';
    $('#editModal').hidden = false;
    document.body.classList.add('modal-open');
  }

  function closeModal() {
    $('#editModal').hidden = true;
    document.body.classList.remove('modal-open');
    selectedId = null;
  }

  async function load() {
    $('#moduleMessage').textContent = 'Loading customers from PostgreSQL…';
    $('#refreshBtn').disabled = true;
    try {
      await A.request('/api/admin/me');
      const data = await A.request('/api/admin/customers');
      customers = Array.isArray(data.customers) ? data.customers : [];
      updateSummary();
      render();
      $('#moduleMessage').textContent = `Showing ${customers.length} customer record${customers.length === 1 ? '' : 's'} from PostgreSQL.`;
    } catch (error) {
      $('#moduleMessage').textContent = error.message;
      $('#tableWrap').hidden = true;
      A.handleAuthError(error);
    } finally {
      $('#refreshBtn').disabled = false;
    }
  }

  async function save(event) {
    event.preventDefault();
    const editing = selectedId !== null;
    const password = $('#customerPassword').value;
    if (!selectedId && password.length < 8) {
      $('#modalMessage').textContent = 'A password with at least 8 characters is required for a new customer.';
      return;
    }
    const payload = {
      name: $('#customerName').value.trim(),
      email: $('#customerEmail').value.trim(),
      phone: $('#customerPhone').value.trim()
    };
    if (password) payload.password = password;
    const button = $('#saveBtn');
    button.disabled = true;
    button.textContent = 'Saving…';
    $('#modalMessage').textContent = '';
    try {
      const path = editing ? '/api/admin/customers/update' : '/api/admin/customers/create';
      if (editing) payload.customer_id = selectedId;
      const data = await A.request(path, { method: 'POST', body: JSON.stringify(payload) });
      closeModal();
      A.showToast(data.message || 'Customer saved successfully.');
      await load();
    } catch (error) {
      $('#modalMessage').textContent = error.message;
      A.handleAuthError(error);
    } finally {
      button.disabled = false;
      button.textContent = editing ? 'Save changes' : 'Create customer';
    }
  }

  if (!A.initShell()) return;
  $('#refreshBtn').addEventListener('click', load);
  $('#searchInput').addEventListener('input', render);
  $('#addBtn').addEventListener('click', () => openModal());
  $('#moduleRows').addEventListener('click', (event) => {
    const button = event.target.closest('[data-edit]');
    if (button) openModal(customers.find(c => Number(c.customer_id) === Number(button.dataset.edit)));
  });
  $('#editForm').addEventListener('submit', save);
  $('#closeModal').addEventListener('click', closeModal);
  $('#cancelModal').addEventListener('click', closeModal);
  $('#editModal').addEventListener('click', (event) => { if (event.target === $('#editModal')) closeModal(); });
  load();
})();
