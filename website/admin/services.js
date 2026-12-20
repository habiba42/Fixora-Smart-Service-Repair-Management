(() => {
  const A = window.FixoraAdmin;
  const $ = (selector) => document.querySelector(selector);
  let services = [];
  let selectedId = null;

  function filtered() {
    const query = $('#searchInput').value.trim().toLowerCase();
    return services.filter(s => [s.service_id, s.service_name].join(' ').toLowerCase().includes(query));
  }

  function updateSummary() {
    const prices = services.map(s => Number(s.base_price || 0)).filter(Number.isFinite);
    const average = prices.length ? prices.reduce((sum, n) => sum + n, 0) / prices.length : 0;
    $('#sumTotal').textContent = services.length.toLocaleString();
    $('#sumAverage').textContent = A.money(average);
    $('#sumLowest').textContent = prices.length ? A.money(Math.min(...prices)) : A.money(0);
    $('#sumHighest').textContent = prices.length ? A.money(Math.max(...prices)) : A.money(0);
  }

  function render() {
    const rows = filtered();
    $('#moduleRows').innerHTML = rows.map(s => `
      <tr>
        <td><strong>#${A.escapeHtml(s.service_id)} · ${A.escapeHtml(s.service_name || 'Service')}</strong></td>
        <td>${A.money(s.base_price)}</td>
        <td>${Number(s.booking_count || 0).toLocaleString()}</td>
        <td><button class="module-action" type="button" data-edit="${Number(s.service_id)}">Edit</button></td>
      </tr>`).join('');
    $('#tableWrap').hidden = rows.length === 0;
    $('#emptyState').hidden = rows.length !== 0;
  }

  function openModal(service = null) {
    selectedId = service ? Number(service.service_id) : null;
    $('#modalTitle').textContent = service ? `Edit service #${service.service_id}` : 'Add service';
    $('#serviceName').value = service?.service_name || '';
    $('#servicePrice').value = service ? Number(service.base_price || 0) : '';
    $('#modalMessage').textContent = '';
    $('#saveBtn').textContent = service ? 'Save changes' : 'Create service';
    $('#editModal').hidden = false;
    document.body.classList.add('modal-open');
  }

  function closeModal() {
    $('#editModal').hidden = true;
    document.body.classList.remove('modal-open');
    selectedId = null;
  }

  async function load() {
    $('#moduleMessage').textContent = 'Loading services from PostgreSQL…';
    $('#refreshBtn').disabled = true;
    try {
      await A.request('/api/admin/me');
      const data = await A.request('/api/admin/services');
      services = Array.isArray(data.services) ? data.services : [];
      updateSummary();
      render();
      $('#moduleMessage').textContent = `Showing ${services.length} service record${services.length === 1 ? '' : 's'} from PostgreSQL.`;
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
    const payload = {
      service_name: $('#serviceName').value.trim(),
      base_price: Number($('#servicePrice').value)
    };
    if (!Number.isFinite(payload.base_price) || payload.base_price < 0) {
      $('#modalMessage').textContent = 'Enter a valid non-negative service price.';
      return;
    }
    const button = $('#saveBtn');
    button.disabled = true;
    button.textContent = 'Saving…';
    $('#modalMessage').textContent = '';
    try {
      const path = editing ? '/api/admin/services/update' : '/api/admin/services/create';
      if (editing) payload.service_id = selectedId;
      const data = await A.request(path, { method: 'POST', body: JSON.stringify(payload) });
      closeModal();
      A.showToast(data.message || 'Service saved successfully.');
      await load();
    } catch (error) {
      $('#modalMessage').textContent = error.message;
      A.handleAuthError(error);
    } finally {
      button.disabled = false;
      button.textContent = editing ? 'Save changes' : 'Create service';
    }
  }

  if (!A.initShell()) return;
  $('#refreshBtn').addEventListener('click', load);
  $('#searchInput').addEventListener('input', render);
  $('#addBtn').addEventListener('click', () => openModal());
  $('#moduleRows').addEventListener('click', (event) => {
    const button = event.target.closest('[data-edit]');
    if (button) openModal(services.find(s => Number(s.service_id) === Number(button.dataset.edit)));
  });
  $('#editForm').addEventListener('submit', save);
  $('#closeModal').addEventListener('click', closeModal);
  $('#cancelModal').addEventListener('click', closeModal);
  $('#editModal').addEventListener('click', (event) => { if (event.target === $('#editModal')) closeModal(); });
  load();
})();
