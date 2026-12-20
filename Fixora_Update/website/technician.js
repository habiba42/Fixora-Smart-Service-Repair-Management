(() => {
  const API = "http://localhost:8080";
  const TOKEN_KEY = "fixora_technician_session_token";
  const $ = s => document.querySelector(s);
  let mode = "signup", technician = null;

  async function request(path, options = {}, auth = true) {
    const headers = new Headers(options.headers || {});
    if (options.body && !headers.has("Content-Type")) headers.set("Content-Type", "application/json");
    const token = sessionStorage.getItem(TOKEN_KEY);
    if (auth && token) headers.set("Authorization", "Bearer " + token);
    let response;
    try { response = await fetch(API + path, { ...options, headers, mode: "cors" }); }
    catch { throw new Error("Cannot connect to Fixora. Check that the backend is running."); }
    let data;
    try { data = await response.json(); } catch { throw new Error("Fixora returned an unreadable response."); }
    if (!response.ok || data.status === "error") throw new Error(data.message || "Request failed.");
    return data;
  }

  function message(text, kind = "") {
    $("#techMessage").textContent = text;
    $("#techMessage").className = "tech-message " + kind;
  }

  function setMode(next) {
    mode = next;
    $("#techSignupTab").classList.toggle("active", mode === "signup");
    $("#techLoginTab").classList.toggle("active", mode === "login");
    $("#techSignupForm").hidden = mode !== "signup";
    $("#techLoginForm").hidden = mode !== "login";
    $("#techAuthTitle").textContent = mode === "signup" ? "Join as a professional" : "Welcome back";
    $("#techAuthDesc").textContent = mode === "signup"
      ? "Create an account. Fixora will review your application before you can sign in."
      : "Log in to view and manage your assigned service requests.";
    message("");
  }

  function showDashboard(profile) {
    technician = profile;
    $("#authPanel").hidden = true;
    $("#techDashboard").hidden = false;
    $("#techWelcome").textContent = "Welcome, " + (profile.name || "Professional");
    loadJobs();
  }

  async function loadJobs() {
    $("#techJobs").innerHTML = '<div class="tech-empty">Loading your assigned jobs…</div>';
    try {
      const data = await request("/api/technician/bookings");
      const jobs = Array.isArray(data.bookings) ? data.bookings : [];
      if (!jobs.length) {
        $("#techJobs").innerHTML = '<div class="tech-empty">No bookings have been assigned to you yet. Refresh this page to check for new work.</div>';
        return;
      }
      $("#techJobs").innerHTML = jobs.map(job => {
        const status = String(job.status || "Pending");
        const canStart = !["In Progress", "Completed", "Cancelled"].includes(status);
        const canComplete = status === "In Progress";
        return `<article class="tech-job">
          <span class="tech-status">${escapeHtml(status)}</span>
          <h3>${escapeHtml(job.service_name || "Service")} · Booking #${escapeHtml(job.booking_id)}</h3>
          <div class="tech-job-meta"><span>Customer: ${escapeHtml(job.customer_name || "Customer")}</span><span>Date: ${escapeHtml(job.booking_date || "—")}</span></div>
          <p><strong>Problem:</strong> ${escapeHtml(job.problem || "—")}<br><strong>Address:</strong> ${escapeHtml(job.address || "—")}<br><strong>Phone:</strong> ${escapeHtml(job.customer_phone || "—")}</p>
          <div class="tech-job-actions">
            ${canStart ? `<button type="button" data-job="${Number(job.booking_id)}" data-status="In Progress">Start job</button>` : ""}
            ${canComplete ? `<button type="button" data-job="${Number(job.booking_id)}" data-status="Completed">Mark completed</button>` : ""}
          </div>
        </article>`;
      }).join("");
    } catch (error) {
      $("#techJobs").innerHTML = `<div class="tech-empty">${escapeHtml(error.message)}</div>`;
    }
  }

  function escapeHtml(value) {
    return String(value ?? "").replace(/[&<>"']/g, c => ({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[c]));
  }

  $("#techSignupTab").addEventListener("click", () => setMode("signup"));
  $("#techLoginTab").addEventListener("click", () => setMode("login"));

  $("#techSignupForm").addEventListener("submit", async event => {
    event.preventDefault();
    const button = $("#techSignupSubmit");
    button.disabled = true; button.textContent = "Submitting…"; message("");
    try {
      const result = await request("/api/technician-auth/signup", {
        method: "POST",
        body: JSON.stringify({
          name: $("#techName").value.trim(),
          email: $("#techEmail").value.trim().toLowerCase(),
          phone: $("#techPhone").value.trim(),
          password: $("#techPassword").value
        })
      }, false);
      $("#techSignupForm").reset();
      message(result.message || "Registration submitted. Wait for admin approval before logging in.", "success");
      setMode("login");
      message(result.message || "Registration submitted. Wait for admin approval before logging in.", "success");
    } catch (error) { message(error.message, "error"); }
    finally { button.disabled = false; button.textContent = "Submit registration ↗"; }
  });

  $("#techLoginForm").addEventListener("submit", async event => {
    event.preventDefault();
    const button = $("#techLoginSubmit");
    button.disabled = true; button.textContent = "Signing in…"; message("");
    try {
      const result = await request("/api/technician-auth/login", {
        method: "POST",
        body: JSON.stringify({ email: $("#techLoginEmail").value.trim().toLowerCase(), password: $("#techLoginPassword").value })
      }, false);
      if (!result.token || !result.technician) throw new Error("Technician login response was incomplete.");
      sessionStorage.setItem(TOKEN_KEY, result.token);
      $("#techLoginForm").reset();
      showDashboard(result.technician);
    } catch (error) { message(error.message, "error"); }
    finally { button.disabled = false; button.textContent = "Log in ↗"; }
  });

  $("#techJobs").addEventListener("click", async event => {
    const button = event.target.closest("[data-job]");
    if (!button) return;
    button.disabled = true;
    try {
      await request("/api/technician/bookings/status", {
        method: "POST",
        body: JSON.stringify({ booking_id: Number(button.dataset.job), status: button.dataset.status })
      });
      await loadJobs();
    } catch (error) { alert(error.message); button.disabled = false; }
  });

  $("#techRefresh").addEventListener("click", loadJobs);
  $("#techLogout").addEventListener("click", async () => {
    try { await request("/api/technician-auth/logout", { method: "POST" }); } catch (_) {}
    sessionStorage.removeItem(TOKEN_KEY);
    technician = null;
    $("#techDashboard").hidden = true;
    $("#authPanel").hidden = false;
    setMode("login");
  });

  async function restore() {
    if (!sessionStorage.getItem(TOKEN_KEY)) return;
    try {
      const data = await request("/api/technician-auth/me");
      showDashboard(data.technician);
    } catch (_) { sessionStorage.removeItem(TOKEN_KEY); }
  }
  setMode("signup");
  restore();
})();