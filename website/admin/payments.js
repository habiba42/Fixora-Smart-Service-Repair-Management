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
    $('#sumPending').textContent = payments.filter(p => ['pending', 'initiated', 'due'].includes(String(p.payment_status || '').toLowerCase())).length.toLocaleString();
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
        <td>${p.payment_method === 'Cash after service' && p.payment_status === 'Due'
          ? (p.booking_status === 'Completed'
              ? `<button class="module-action-btn" type="button" data-collect-cash="${A.escapeHtml(p.payment_id)}">Mark collected</button>`
              : '<span class="module-action-muted">After service completion</span>')
          : '—'}</td>
      </tr>`).join('');
    $('#tableWrap').hidden = rows.length === 0;
    $('#emptyState').hidden = rows.length !== 0;
    document.querySelectorAll('[data-collect-cash]').forEach(button => {
      button.addEventListener('click', async () => {
        const paymentId = Number(button.dataset.collectCash);
        if (!paymentId || !window.confirm('Confirm that the technician has collected the cash after service completion?')) return;
        button.disabled = true;
        try {
          await A.request('/api/admin/payments/collect-cash', {
            method: 'POST', body: JSON.stringify({ payment_id: paymentId })
          });
          A.showToast('Cash collection recorded.');
          await load();
        } catch (error) {
          A.showToast(error.message);
          button.disabled = false;
        }
      });
    });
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
