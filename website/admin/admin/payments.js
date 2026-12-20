(() => {
  const A = window.FixoraAdmin;
  const $ = (selector) => document.querySelector(selector);
  let payments = [];

  function filtered() {
    const query = $('#searchInput').value.trim().toLowerCase();
    const status = $('#statusFilter').value.toLowerCase();
    return payments.filter(p => {
      const matchesStatus = status === 'all' || String(p.payment_status || '').toLowerCase() === status;
      const haystack = [p.payment_id, p.booking_id, p.customer_name, p.customer_email, p.customer_phone, p.payment_method, p.payment_status].join(' ').toLowerCase();
      return matchesStatus && (!query || haystack.includes(query));
    });
  }

  function updateSummary() {
    $('#sumTotal').textContent = payments.length.toLocaleString();
    $('#sumPending').textContent = payments.filter(p => String(p.payment_status || '').toLowerCase() === 'pending').length.toLocaleString();
    $('#sumSuccessful').textContent = payments.filter(p => ['successful', 'paid', 'completed'].includes(String(p.payment_status || '').toLowerCase())).length.toLocaleString();
    $('#sumAmount').textContent = A.money(payments.reduce((sum, p) => sum + Number(p.amount || 0), 0));
  }

  function render() {
    const rows = filtered();
    $('#moduleRows').innerHTML = rows.map(p => `
      <tr>
        <td><strong>#${A.escapeHtml(p.payment_id)}</strong><small>${A.escapeHtml(p.payment_date ? A.dateLabel(p.payment_date) : '')}</small></td>
        <td><strong>#${A.escapeHtml(p.booking_id)}</strong></td>
        <td><strong>${A.escapeHtml(p.customer_name || 'Customer')}</strong><small>${A.escapeHtml(p.customer_email || p.customer_phone || '')}</small></td>
        <td>${A.money(p.amount)}</td>
        <td>${A.escapeHtml(p.payment_method || '—')}</td>
        <td><span class="module-status status-${A.statusClass(p.payment_status)}">${A.escapeHtml(p.payment_status || 'Pending')}</span></td>
        <td>${A.escapeHtml(A.dateLabel(p.payment_date))}</td>
      </tr>`).join('');
    $('#tableWrap').hidden = rows.length === 0;
    $('#emptyState').hidden = rows.length !== 0;
  }

  async function load() {
    $('#moduleMessage').textContent = 'Loading payment records from PostgreSQL…';
    $('#refreshBtn').disabled = true;
    try {
      await A.request('/api/admin/me');
      const data = await A.request('/api/admin/payments');
      payments = Array.isArray(data.payments) ? data.payments : [];
      updateSummary();
      render();
      $('#moduleMessage').textContent = `Showing ${payments.length} payment record${payments.length === 1 ? '' : 's'} from PostgreSQL.`;
    } catch (error) {
      $('#moduleMessage').textContent = error.message;
      $('#tableWrap').hidden = true;
      A.handleAuthError(error);
    } finally {
      $('#refreshBtn').disabled = false;
    }
  }

  if (!A.initShell()) return;
  $('#refreshBtn').addEventListener('click', load);
  $('#searchInput').addEventListener('input', render);
  $('#statusFilter').addEventListener('change', render);
  load();
})();
