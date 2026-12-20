(() => {
  const A = window.FixoraAdmin;
  const $ = (selector) => document.querySelector(selector);
  let technicians = [];
  let selectedId = null;

  function filtered() {
    const query = $('#searchInput').value.trim().toLowerCase();
    return technicians.filter(t => [t.technician_id, t.name, t.phone, t.email].join(' ').toLowerCase().includes(query));
  }

  function updateSummary() {
    const jobs = technicians.reduce((sum, t) => sum + Number(t.active_jobs || 0), 0);
    const rated = technicians.filter(t => Number(t.rating || 0) > 0);
    const averageRating = rated.length ? rated.reduce((sum, t) => sum + Number(t.rating || 0), 0) / rated.length : 0;
    const averageDistance = technicians.length ? technicians.reduce((sum, t) => sum + Number(t.distance || 0), 0) / technicians.length : 0;
    $('#sumTotal').textContent = technicians.length.toLocaleString();
    $('#sumJobs').textContent = jobs.toLocaleString();
    $('#sumRating').textContent = averageRating.toFixed(1);
    $('#sumDistance').textContent = averageDistance.toFixed(1);
  }

  function render() {
    const rows = filtered();
    $('#moduleRows').innerHTML = rows.map(t => `
      <tr>
        <td><strong>#${A.escapeHtml(t.technician_id)} · ${A.escapeHtml(t.name || 'Technician')}</strong><br><small>${A.escapeHtml(t.email || 'Admin-created profile')}</small></td>
        <td>${A.escapeHtml(t.phone || '—')}</td>
        <td>${Number(t.distance || 0).toLocaleString()}</td>
        <td>${Number(t.rating || 0).toFixed(1)} ★</td>
        <td>${Number(t.active_jobs || 0).toLocaleString()}</td>
        <td>${t.is_approved ? '<span class="status-badge status-success">Approved</span>' : '<span class="status-badge status-warning">Awaiting approval</span>'}</td>
        <td>${!t.is_approved ? `<button class="module-action" type="button" data-approve="${Number(t.technician_id)}">Approve</button>` : ''} <button class="module-action" type="button" data-edit="${Number(t.technician_id)}">Edit</button></td>
      </tr>`).join('');
    $('#tableWrap').hidden = rows.length === 0;
    $('#emptyState').hidden = rows.length !== 0;
  }

  function openModal(technician = null) {
    selectedId = technician ? Number(technician.technician_id) : null;
    $('#modalTitle').textContent = technician ? `Edit technician #${technician.technician_id}` : 'Add technician';
    $('#technicianName').value = technician?.name || '';
    $('#technicianPhone').value = technician?.phone || '';
    $('#technicianDistance').value = Number(technician?.distance || 0);
    $('#modalMessage').textContent = '';
    $('#saveBtn').textContent = technician ? 'Save changes' : 'Create technician';
    $('#editModal').hidden = false;
    document.body.classList.add('modal-open');
  }

  function closeModal() {
    $('#editModal').hidden = true;
    document.body.classList.remove('modal-open');
    selectedId = null;
  }

  async function load() {
    $('#moduleMessage').textContent = 'Loading technicians from PostgreSQL…';
    $('#refreshBtn').disabled = true;
    try {
      await A.request('/api/admin/me');
      const data = await A.request('/api/admin/technicians');
      technicians = Array.isArray(data.technicians) ? data.technicians : [];
      updateSummary();
      render();
      $('#moduleMessage').textContent = `Showing ${technicians.length} technician record${technicians.length === 1 ? '' : 's'} from PostgreSQL.`;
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
      name: $('#technicianName').value.trim(),
      phone: $('#technicianPhone').value.trim(),
      distance: Number($('#technicianDistance').value)
    };
    if (!Number.isFinite(payload.distance) || payload.distance < 0) {
      $('#modalMessage').textContent = 'Enter a valid non-negative distance value.';
      return;
    }
    const button = $('#saveBtn');
    button.disabled = true;
    button.textContent = 'Saving…';
    $('#modalMessage').textContent = '';
    try {
      const path = editing ? '/api/admin/technicians/update' : '/api/admin/technicians/create';
      if (editing) payload.technician_id = selectedId;
      const data = await A.request(path, { method: 'POST', body: JSON.stringify(payload) });
      closeModal();
      A.showToast(data.message || 'Technician saved successfully.');
      await load();
    } catch (error) {
      $('#modalMessage').textContent = error.message;
      A.handleAuthError(error);
    } finally {
      button.disabled = false;
      button.textContent = editing ? 'Save changes' : 'Create technician';
    }
  }

  if (!A.initShell()) return;
  $('#refreshBtn').addEventListener('click', load);
  $('#searchInput').addEventListener('input', render);
  $('#addBtn').addEventListener('click', () => openModal());
  $('#moduleRows').addEventListener('click', async (event) => {
    const approveButton = event.target.closest('[data-approve]');
    if (approveButton) {
      approveButton.disabled = true;
      try {
        const data = await A.request('/api/admin/technicians/approval', {
          method: 'POST',
          body: JSON.stringify({ technician_id: Number(approveButton.dataset.approve), is_approved: true })
        });
        A.showToast(data.message || 'Technician approved.');
        await load();
      } catch (error) {
        A.showToast(error.message);
        A.handleAuthError(error);
        approveButton.disabled = false;
      }
      return;
    }
    const button = event.target.closest('[data-edit]');
    if (button) openModal(technicians.find(t => Number(t.technician_id) === Number(button.dataset.edit)));
  });
  $('#editForm').addEventListener('submit', save);
  $('#closeModal').addEventListener('click', closeModal);
  $('#cancelModal').addEventListener('click', closeModal);
  $('#editModal').addEventListener('click', (event) => { if (event.target === $('#editModal')) closeModal(); });
  load();
})();
