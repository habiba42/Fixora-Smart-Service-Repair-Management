const API = "http://localhost:8080";
const TOKEN_KEY = "fixora_session_token";

const translations = {
  en: {
    announcement:"Reliable home services, without the runaround.",navServices:"Services",navHow:"How it works",navPros:"For professionals",login:"Log in",getStarted:"Get started ↗",myBookings:"My bookings",logout:"Log out",
    heroEyebrow:"THE SMARTER WAY TO GET IT FIXED",heroTitle:"Your home,<br><em>in good hands.</em>",heroSub:"From the little fixes to the big jobs, find trusted professionals and get your day back.",searchPlaceholder:"What do you need help with?",locationLabel:"Browse services available in your area",verifiedPros:"Technician availability shown for your selected date",customerTrust:"Choose a service, select a technician and track your booking.",safeBooking:"Clear booking and payment status",availableToday:"Find an available technician",localExperts:"Availability depends on your selected date",peaceOfMind:"Peace of mind, built in.",supportText:"Support from request to done",
    exploreEyebrow:"WHAT CAN WE HELP WITH?",servicesTitle:"A better fix for<br>every <em>to-do.</em>",viewAll:"Explore all services ↗",electrical:"Electrical",electricalSub:"Wiring, repairs & installation",plumbing:"Plumbing",plumbingSub:"Leaks, pipes & fittings",maintenance:"Home maintenance",maintenanceSub:"AC, appliances & carpentry",automobile:"Automobile",automobileSub:"Servicing, tyres & diagnostics",
    simpleEyebrow:"LESS STRESS. MORE LIVING.",howTitle:"From “oh no”<br>to <em>all good.</em>",howSub:"A clear process, great people and updates at every step. That's the Fixora difference.",findService:"Find your service ↗",step1Title:"Tell us what’s up",step1Sub:"Browse a real service, describe the issue and choose a date.",step2Title:"Choose your technician",step2Sub:"See technicians available for your selected date and choose who will visit.",step3Title:"Track your booking",step3Sub:"Follow booking progress and view payment details from your account.",
    proEyebrow:"GOOD WORK DESERVES TO GROW",proTitle:"Are you the<br><em>fix-it person?</em>",proSub:"Join a community of skilled professionals. Get discovered, manage requests and grow your work with Fixora.",joinPro:"Become a professional ↗",footerLine:"Making everyday fixes feel a little more effortless.",footerLocation:"Made for homes in Bangladesh.",welcome:"WELCOME TO FIXORA",createAccount:"Create your account",modalDesc:"One account to book, manage and track your services.",signUp:"Sign up",fullName:"Full name",password:"Password",demoNote:"Your account is securely connected to Fixora.",
    bookingHistory:"BOOKING HISTORY",dashboardTitle:"Your service dashboard",dashboardSub:"Review your bookings and follow each service request.",refresh:"Refresh",bookingTitle:"Book a service",bookingIntro:"Choose a date and the professional you want.",serviceLabel:"Selected service",chooseDate:"Preferred date",problemLabel:"Describe the problem",problemPlaceholder:"Tell the professional what needs to be fixed",addressLabel:"Service address",addressPlaceholder:"House, road, area, city",chooseTechnician:"Choose your technician",confirmBooking:"Confirm booking",bookNow:"Book this service ↗",searchResults:"AVAILABLE SERVICES",searchLoading:"Loading services…",searchNoMatch:"No matching service was found. Try another search.",searchError:"Could not load services. Check that the Fixora backend is running.",price:"Starting price",technicianLoading:"Checking available technicians…",noTechnicians:"No technicians are available for this date. Please choose another date.",chooseTechnicianFirst:"Please choose a technician.",rating:"Rating",activeJobs:"Active jobs",distance:"Distance",noBookings:"You do not have any bookings yet. Search for a service to get started.",loadingBookings:"Loading your bookings…",bookingId:"Booking ID",service:"Service",technician:"Technician",date:"Date",status:"Status",problem:"Problem",address:"Address",payment:"Payment",notPaid:"Not paid",callTechnician:"Call technician",loginToBook:"Please log in or create an account before booking.",bookingSuccess:"Booking confirmed. Your booking ID",bookingError:"Booking could not be completed.",serviceUnavailable:"This service is not currently available online.",signupSuccess:"Your Fixora account is ready.",loginSuccess:"Welcome back to Fixora.",networkError:"Could not connect to Fixora. Make sure the backend is running on port 8080.",professionalNext:"Professional registration will be added in a later phase.",noDate:"Please select a booking date.",requiredFields:"Please complete all booking details.",sessionExpired:"Your session has expired. Please log in again.",paymentMethodTitle:"Choose payment method",paymentMethodIntro:"Pay online now or pay cash after the service is completed.",bkashPaymentNote:"Online payment through SSLCommerz",nagadPaymentNote:"Online payment through SSLCommerz",cashAfterService:"Cash after service",cashAfterServiceNote:"Pay the technician after the repair is completed.",onlineGatewayNote:"For bKash or Nagad, SSLCommerz will show the mobile-banking channels enabled for your merchant account.",cashBookingSaved:"Booking confirmed. Pay the technician after the service is completed.",gatewayStarting:"Opening secure payment…",gatewayUnavailable:"Your booking was saved, but the payment gateway could not be reached. You can retry payment from this booking.",payWithBkash:"Pay with bKash",payWithNagad:"Pay with Nagad",paymentSuccess:"Online payment verified successfully.",paymentReview:"Payment received and held for additional review. Please contact Fixora support.",paymentFailed:"Online payment failed. You can retry from My Bookings.",paymentCancelled:"Payment was cancelled. You can retry from My Bookings.",paymentPending:"Payment is awaiting verification. Do not pay again until the status is updated."
  },
  bn: {
    announcement:"বিশ্বস্ত হোম সার্ভিস, ঝামেলা ছাড়াই।",navServices:"সার্ভিসসমূহ",navHow:"যেভাবে কাজ করে",navPros:"প্রফেশনালদের জন্য",login:"লগ ইন",getStarted:"শুরু করুন ↗",myBookings:"আমার বুকিং",logout:"লগ আউট",
    heroEyebrow:"সমস্যা সমাধানের আরও স্মার্ট উপায়",heroTitle:"আপনার ঘর,<br><em>নিরাপদ হাতে।</em>",heroSub:"ছোটখাটো মেরামত থেকে বড় কাজ—বিশ্বস্ত পেশাদার খুঁজুন, সময় বাঁচান।",searchPlaceholder:"কোন সার্ভিসটি প্রয়োজন?",locationLabel:"আপনার এলাকার সার্ভিসগুলো দেখুন",verifiedPros:"নির্বাচিত তারিখ অনুযায়ী টেকনিশিয়ানের প্রাপ্যতা দেখুন",customerTrust:"সার্ভিস বেছে নিন, টেকনিশিয়ান নির্বাচন করুন এবং বুকিং ট্র্যাক করুন।",safeBooking:"বুকিং ও পেমেন্টের পরিষ্কার স্ট্যাটাস",availableToday:"উপলভ্য টেকনিশিয়ান খুঁজুন",localExperts:"নির্বাচিত তারিখ অনুযায়ী প্রাপ্যতা দেখানো হবে",peaceOfMind:"নিশ্চিন্ত সেবার অভিজ্ঞতা।",supportText:"অনুরোধ থেকে কাজ শেষ পর্যন্ত সহায়তা",
    exploreEyebrow:"কী ধরনের সাহায্য প্রয়োজন?",servicesTitle:"প্রতিটি কাজের<br><em>সঠিক সমাধান।</em>",viewAll:"সব সার্ভিস দেখুন ↗",electrical:"ইলেকট্রিক্যাল",electricalSub:"ওয়্যারিং, মেরামত ও ইনস্টলেশন",plumbing:"প্লাম্বিং",plumbingSub:"পাইপ, লিক ও ফিটিংস",maintenance:"হোম মেইনটেন্যান্স",maintenanceSub:"এসি, যন্ত্রপাতি ও কাঠের কাজ",automobile:"অটোমোবাইল",automobileSub:"সার্ভিসিং, টায়ার ও ডায়াগনস্টিক",
    simpleEyebrow:"কম ঝামেলা। বেশি স্বস্তি।",howTitle:"“কী বিপদ!” থেকে<br><em>“সব ঠিক!”</em>",howSub:"সহজ প্রক্রিয়া, দক্ষ মানুষ এবং প্রতিটি ধাপে আপডেট—এটাই Fixora-র পার্থক্য।",findService:"সার্ভিস খুঁজুন ↗",step1Title:"সমস্যাটি জানান",step1Sub:"সার্ভিস বেছে নিন, সমস্যার বিবরণ দিন এবং তারিখ নির্বাচন করুন।",step2Title:"টেকনিশিয়ান নির্বাচন করুন",step2Sub:"নির্বাচিত তারিখে উপলভ্য টেকনিশিয়ান দেখে পছন্দ করুন।",step3Title:"বুকিং ট্র্যাক করুন",step3Sub:"বুকিংয়ের অগ্রগতি ও পেমেন্টের তথ্য দেখুন।",
    proEyebrow:"দক্ষ কাজের আরও সুযোগ",proTitle:"আপনি কি দক্ষ<br><em>সার্ভিস প্রফেশনাল?</em>",proSub:"দক্ষ পেশাদারদের কমিউনিটিতে যুক্ত হোন। কাজের অনুরোধ পরিচালনা করুন এবং Fixora-র মাধ্যমে কাজ বাড়ান।",joinPro:"প্রফেশনাল হিসেবে যুক্ত হোন ↗",footerLine:"দৈনন্দিন মেরামতকে আরও সহজ করে তুলি।",footerLocation:"বাংলাদেশের পরিবারের জন্য তৈরি।",welcome:"FIXORA-তে স্বাগতম",createAccount:"অ্যাকাউন্ট তৈরি করুন",modalDesc:"সার্ভিস বুকিং, পরিচালনা ও ট্র্যাকিং—সব এক অ্যাকাউন্টে।",signUp:"সাইন আপ",fullName:"পুরো নাম",password:"পাসওয়ার্ড",demoNote:"আপনার অ্যাকাউন্ট Fixora-র সঙ্গে নিরাপদভাবে সংযুক্ত।",
    bookingHistory:"বুকিংয়ের ইতিহাস",dashboardTitle:"আপনার সার্ভিস ড্যাশবোর্ড",dashboardSub:"আপনার বুকিং দেখুন এবং প্রতিটি সার্ভিসের অগ্রগতি অনুসরণ করুন।",refresh:"রিফ্রেশ",bookingTitle:"সার্ভিস বুক করুন",bookingIntro:"তারিখ এবং পছন্দের প্রফেশনাল নির্বাচন করুন।",serviceLabel:"নির্বাচিত সার্ভিস",chooseDate:"পছন্দের তারিখ",problemLabel:"সমস্যার বিবরণ",problemPlaceholder:"কী মেরামত করতে হবে তা লিখুন",addressLabel:"সার্ভিসের ঠিকানা",addressPlaceholder:"বাড়ি, রোড, এলাকা, শহর",chooseTechnician:"টেকনিশিয়ান নির্বাচন করুন",confirmBooking:"বুকিং নিশ্চিত করুন",bookNow:"এই সার্ভিস বুক করুন ↗",searchResults:"উপলভ্য সার্ভিস",searchLoading:"সার্ভিস লোড হচ্ছে…",searchNoMatch:"মিল থাকা কোনো সার্ভিস পাওয়া যায়নি। অন্যভাবে সার্চ করুন।",searchError:"সার্ভিস লোড করা যায়নি। Fixora backend চালু আছে কি না দেখুন।",price:"শুরুর মূল্য",technicianLoading:"উপলভ্য টেকনিশিয়ান খোঁজা হচ্ছে…",noTechnicians:"এই তারিখে কোনো টেকনিশিয়ান পাওয়া যায়নি। অন্য তারিখ নির্বাচন করুন।",chooseTechnicianFirst:"একজন টেকনিশিয়ান নির্বাচন করুন।",rating:"রেটিং",activeJobs:"চলমান কাজ",distance:"দূরত্ব",noBookings:"এখনো কোনো বুকিং নেই। শুরু করতে একটি সার্ভিস সার্চ করুন।",loadingBookings:"আপনার বুকিং লোড হচ্ছে…",bookingId:"বুকিং আইডি",service:"সার্ভিস",technician:"টেকনিশিয়ান",date:"তারিখ",status:"স্ট্যাটাস",problem:"সমস্যা",address:"ঠিকানা",payment:"পেমেন্ট",notPaid:"পেমেন্ট করা হয়নি",callTechnician:"টেকনিশিয়ানকে কল করুন",loginToBook:"বুকিং করার আগে লগ ইন করুন অথবা অ্যাকাউন্ট তৈরি করুন।",bookingSuccess:"বুকিং নিশ্চিত হয়েছে। আপনার বুকিং আইডি",bookingError:"বুকিং সম্পন্ন করা যায়নি।",serviceUnavailable:"এই সার্ভিসটি বর্তমানে অনলাইনে পাওয়া যাচ্ছে না।",signupSuccess:"আপনার Fixora অ্যাকাউন্ট তৈরি হয়েছে।",loginSuccess:"Fixora-তে আবারও স্বাগতম।",networkError:"Fixora-র সঙ্গে সংযোগ করা যায়নি। Backend চালু আছে কি না দেখুন।",professionalNext:"পরবর্তী ধাপে প্রফেশনাল রেজিস্ট্রেশন যুক্ত হবে।",noDate:"বুকিংয়ের তারিখ নির্বাচন করুন।",requiredFields:"বুকিংয়ের সব তথ্য পূরণ করুন।",sessionExpired:"আপনার সেশনের মেয়াদ শেষ হয়েছে। আবার লগ ইন করুন।",paymentMethodTitle:"পেমেন্ট পদ্ধতি নির্বাচন করুন",paymentMethodIntro:"অনলাইনে পেমেন্ট করুন অথবা সার্ভিস শেষ হলে নগদ দিন।",bkashPaymentNote:"SSLCommerz-এর মাধ্যমে অনলাইন পেমেন্ট",nagadPaymentNote:"SSLCommerz-এর মাধ্যমে অনলাইন পেমেন্ট",cashAfterService:"সার্ভিস শেষে নগদ পেমেন্ট",cashAfterServiceNote:"মেরামতের কাজ শেষ হলে টেকনিশিয়ানকে টাকা দিন।",onlineGatewayNote:"bKash বা Nagad নির্বাচন করলে SSLCommerz আপনার মার্চেন্ট অ্যাকাউন্টে চালু থাকা মোবাইল ব্যাংকিং অপশন দেখাবে।",cashBookingSaved:"বুকিং নিশ্চিত হয়েছে। সার্ভিস শেষে টেকনিশিয়ানকে টাকা দিন।",gatewayStarting:"নিরাপদ পেমেন্ট পেজ খোলা হচ্ছে…",gatewayUnavailable:"বুকিং সংরক্ষিত হয়েছে, কিন্তু পেমেন্ট গেটওয়েতে সংযোগ করা যায়নি। আবার চেষ্টা করুন।",payWithBkash:"bKash দিয়ে পেমেন্ট",payWithNagad:"Nagad দিয়ে পেমেন্ট",paymentSuccess:"অনলাইন পেমেন্ট সফলভাবে যাচাই হয়েছে।",paymentReview:"পেমেন্ট পাওয়া গেছে, অতিরিক্ত যাচাই চলছে। Fixora সাপোর্টে যোগাযোগ করুন।",paymentFailed:"অনলাইন পেমেন্ট ব্যর্থ হয়েছে। My Bookings থেকে আবার চেষ্টা করুন।",paymentCancelled:"পেমেন্ট বাতিল হয়েছে। My Bookings থেকে আবার চেষ্টা করুন।",paymentPending:"পেমেন্ট যাচাইয়ের অপেক্ষায় আছে। স্ট্যাটাস আপডেট না হওয়া পর্যন্ত আবার পেমেন্ট করবেন না।"
  }
};

let lang = "en", authMode = "signup", currentCustomer = null;
let services = [], selectedService = null, pendingService = null, technicianRequestNumber = 0;
let retryPaymentBookingId = null;
const $ = selector => document.querySelector(selector);

function escapeHtml(value) {
  return String(value ?? "").replace(/[&<>"']/g, c => ({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[c]));
}
function localDateString(date = new Date()) {
  return `${date.getFullYear()}-${String(date.getMonth()+1).padStart(2,"0")}-${String(date.getDate()).padStart(2,"0")}`;
}
function showToast(message) {
  const toast = $("#toast"); toast.textContent = message; toast.classList.add("show");
  clearTimeout(showToast.timer); showToast.timer = setTimeout(() => toast.classList.remove("show"), 3500);
}
async function apiRequest(path, options = {}, useAuth = true) {
  const headers = new Headers(options.headers || {});
  if (options.body && !headers.has("Content-Type")) headers.set("Content-Type", "application/json");
  const token = sessionStorage.getItem(TOKEN_KEY);
  if (useAuth && token) headers.set("Authorization", "Bearer " + token);
  let response;
  try { response = await fetch(API + path, {...options, headers, mode:"cors"}); }
  catch { throw new Error(translations[lang].networkError); }
  let data;
  try { data = await response.json(); } catch { throw new Error("Fixora returned an unreadable response."); }
  if (!response.ok || data.status === "error") throw new Error(data.message || "Request failed.");
  return data;
}
function applyLanguage() {
  document.documentElement.lang = lang;
  document.querySelectorAll("[data-i18n]").forEach(el => { const key=el.dataset.i18n; if (translations[lang][key]) el.innerHTML=translations[lang][key]; });
  document.querySelectorAll("[data-i18n-placeholder]").forEach(el => { const key=el.dataset.i18nPlaceholder; if (translations[lang][key]) el.placeholder=translations[lang][key]; });
  $("#langToggle").textContent = lang === "en" ? "বাংলা" : "English";
  updateAccountUI();
  if ($("#authModal").classList.contains("show")) setAuthMode(authMode);
}
$("#langToggle").addEventListener("click", () => { lang = lang === "en" ? "bn" : "en"; applyLanguage(); });
function updateAccountUI() {
  const loggedIn = Boolean(currentCustomer);
  $("#dashboardOpen").hidden = !loggedIn; $("#logoutButton").hidden = !loggedIn;
  $("#loginOpen").hidden = loggedIn; $("#signupOpen").hidden = loggedIn;
  $("#customerDashboard").hidden = !loggedIn;
  if (loggedIn) $("#dashboardGreeting").textContent = (lang === "en" ? "Welcome, " : "স্বাগতম, ") + currentCustomer.name;
}
function openAuth(mode) { $("#authModal").classList.add("show"); $("#authModal").setAttribute("aria-hidden","false"); setAuthMode(mode); }
function closeAuth() { $("#authModal").classList.remove("show"); $("#authModal").setAttribute("aria-hidden","true"); }
function setAuthMode(mode) {
  authMode=mode; $("#tabSignup").classList.toggle("active",mode==="signup"); $("#tabLogin").classList.toggle("active",mode==="login");
  $("#authName").parentElement.hidden = mode!=="signup"; $("#authName").required = mode==="signup";
  $("#modalTitle").textContent=translations[lang][mode==="signup"?"createAccount":"login"];
  $("#authSubmit").textContent=translations[lang][mode==="signup"?"createAccount":"login"]+" ↗";
  $("#authNote").textContent=translations[lang].demoNote;
}
$("#loginOpen").addEventListener("click",()=>openAuth("login"));
$("#signupOpen").addEventListener("click",()=>openAuth("signup"));
$("#modalClose").addEventListener("click",closeAuth);
$("#tabSignup").addEventListener("click",()=>setAuthMode("signup"));
$("#tabLogin").addEventListener("click",()=>setAuthMode("login"));
$("#authModal").addEventListener("click",e=>{if(e.target===$("#authModal"))closeAuth();});

$("#authForm").addEventListener("submit",async e=>{
  e.preventDefault(); const name=$("#authName").value.trim(), email=$("#authEmail").value.trim().toLowerCase(), password=$("#authPassword").value, button=$("#authSubmit");
  button.disabled=true; button.textContent=lang==="en"?"Please wait…":"অপেক্ষা করুন…";
  try {
    const endpoint=authMode==="signup"?"/api/auth/signup":"/api/auth/login";
    const body=authMode==="signup"?{name,email,password}:{email,password};
    const result=await apiRequest(endpoint,{method:"POST",body:JSON.stringify(body)},false);
    if(!result.token||!result.customer) throw new Error("Authentication response was incomplete.");
    sessionStorage.setItem(TOKEN_KEY,result.token); currentCustomer=result.customer; updateAccountUI(); closeAuth(); $("#authForm").reset();
    showToast(translations[lang][authMode==="signup"?"signupSuccess":"loginSuccess"]); await loadBookings();
    if(pendingService){const service=pendingService;pendingService=null;startBooking(service);}
  } catch(error){showToast(error.message||"Authentication failed.");}
  finally{button.disabled=false;setAuthMode(authMode);}
});
async function restoreSession(){
  if(!sessionStorage.getItem(TOKEN_KEY))return;
  try{const result=await apiRequest("/api/auth/me");currentCustomer=result.customer;updateAccountUI();await loadBookings();}
  catch{sessionStorage.removeItem(TOKEN_KEY);currentCustomer=null;updateAccountUI();}
}
async function logoutCustomer(){
  try{await apiRequest("/api/auth/logout",{method:"POST"});}catch(error){console.warn("Logout request failed:",error.message);}
  sessionStorage.removeItem(TOKEN_KEY);currentCustomer=null;$("#bookingList").innerHTML="";updateAccountUI();showToast(lang==="en"?"You have logged out.":"আপনি লগ আউট করেছেন।");
}
$("#logoutButton").addEventListener("click",logoutCustomer);
$("#dashboardOpen").addEventListener("click",()=>{$("#customerDashboard").hidden=false;$("#customerDashboard").scrollIntoView({behavior:"smooth"});loadBookings();});
$("#refreshBookings").addEventListener("click",loadBookings);
function formatMoney(value){const n=Number(value);return Number.isFinite(n)?"৳"+n.toLocaleString("en-BD",{maximumFractionDigits:0}):"—";}
function formatDate(value){if(!value)return"—";const d=/^\d{4}-\d{2}-\d{2}$/.test(String(value))?new Date(value+"T00:00:00"):new Date(value);return Number.isNaN(d.getTime())?escapeHtml(value):new Intl.DateTimeFormat(lang==="bn"?"bn-BD":"en-GB",{day:"numeric",month:"short",year:"numeric"}).format(d);}

// Live service catalogue: cards and search results are rendered from PostgreSQL.
const getServiceName=s=>s.service_name||s.name||"Service";
const getServiceId=s=>s.service_id??s.id;
function serviceIcon(name) {
  const value=String(name||"").toLowerCase();
  if (value.includes("electric")) return "ϟ";
  if (value.includes("plumb")) return "⌁";
  if (value.includes("ac") || value.includes("cool")) return "❄";
  if (value.includes("auto") || value.includes("car")) return "⚙";
  return "✦";
}
function renderServiceCards() {
  const grid=$("#serviceGrid");
  if(!services.length){grid.innerHTML=`<div class="empty-state">No services are currently listed. Please check again later.</div>`;return;}
  grid.innerHTML=services.map((s,i)=>`<button class="service-card" type="button" data-service-id="${escapeHtml(getServiceId(s))}"><span class="service-emoji">${serviceIcon(getServiceName(s))}</span><span class="service-count">${String(i+1).padStart(2,"0")} / FIXORA</span><b>${escapeHtml(getServiceName(s))}</b><small>View service details and available technicians</small><span class="service-price">${formatMoney(s.base_price)} starting price</span><span class="card-link">↗</span></button>`).join("");
}
async function loadServices(){
  try{const result=await apiRequest("/api/services",{},false);services=Array.isArray(result.services)?result.services:[];renderServiceCards();}
  catch(error){services=[];renderServiceCards();console.error("Service loading failed:",error);}
}
function renderServiceResults(query){
  const box=$("#searchResults");
  if(!services.length){box.innerHTML=`<div class="empty-state">${escapeHtml(translations[lang].searchError)}</div>`;return;}
  const matches=services.filter(s=>getServiceName(s).toLowerCase().includes(query.trim().toLowerCase()));
  if(!matches.length){box.innerHTML=`<div class="empty-state">${escapeHtml(translations[lang].searchNoMatch)}</div>`;return;}
  box.innerHTML=`<p class="results-heading">${escapeHtml(translations[lang].searchResults)}</p>`+matches.map(s=>`<article class="result-card"><div><span class="result-kicker">FIXORA SERVICE</span><h3>${escapeHtml(getServiceName(s))}</h3><p>${escapeHtml(translations[lang].price)}: <strong>${formatMoney(s.base_price)}</strong></p></div><button class="btn btn-dark" type="button" data-book-service="${escapeHtml(getServiceId(s))}">${escapeHtml(translations[lang].bookNow)}</button></article>`).join("");
  box.querySelectorAll("[data-book-service]").forEach(button=>button.addEventListener("click",()=>{const s=services.find(item=>String(getServiceId(item))===button.dataset.bookService);if(s)startBooking(s);}));
}
async function searchServices(){const q=$("#serviceSearch").value.trim();if(!q){showToast(lang==="en"?"Enter a service to search.":"সার্ভিসের নাম লিখুন।");return;}$("#searchResults").innerHTML=`<div class="empty-state">${escapeHtml(translations[lang].searchLoading)}</div>`;if(!services.length)await loadServices();renderServiceResults(q);}
$("#searchButton").addEventListener("click",searchServices);
$("#serviceSearch").addEventListener("keydown",e=>{if(e.key==="Enter")searchServices();});
$("#serviceGrid").addEventListener("click",event=>{const button=event.target.closest("[data-service-id]");if(!button)return;const service=services.find(item=>String(getServiceId(item))===button.dataset.serviceId);if(service)startBooking(service);});
document.querySelectorAll("[data-step-action]").forEach(step=>step.addEventListener("click",()=>{
  const action=step.dataset.stepAction;
  if(action==="services"){ $("#services").scrollIntoView({behavior:"smooth"}); }
  else if(action==="technicians"){ $("#services").scrollIntoView({behavior:"smooth"}); showToast(lang==="en"?"Choose a service to see technicians available for your date.":"আপনার তারিখে উপলভ্য টেকনিশিয়ান দেখতে একটি সার্ভিস বেছে নিন।"); }
  else if(action==="tracking"){
    if(currentCustomer){$("#customerDashboard").hidden=false;$("#customerDashboard").scrollIntoView({behavior:"smooth"});loadBookings();}
    else {openAuth("login");showToast(translations[lang].loginToBook);}
  }
}));

// Booking: available technicians are loaded for the date selected by the customer.
function startBooking(service){
  if(!currentCustomer){pendingService=service;openAuth("login");showToast(translations[lang].loginToBook);return;}
  selectedService=service;retryPaymentBookingId=null;$("#bookingServiceId").value=getServiceId(service);$("#bookingServiceName").textContent=getServiceName(service);
  $("#bookingDate").min=localDateString();$("#bookingDate").value=localDateString();$("#bookingProblem").value="";$("#bookingAddress").value="";$("#technicianOptions").innerHTML="";
  $("#bookingModal").classList.add("show");$("#bookingModal").setAttribute("aria-hidden","false");loadTechnicians($("#bookingDate").value);
}
function closeBooking(){$("#bookingModal").classList.remove("show");$("#bookingModal").setAttribute("aria-hidden","true");}
$("#bookingClose").addEventListener("click",closeBooking);
$("#bookingModal").addEventListener("click",e=>{if(e.target===$("#bookingModal"))closeBooking();});
$("#bookingDate").addEventListener("change",()=>{if($("#bookingDate").value)loadTechnicians($("#bookingDate").value);});
async function loadTechnicians(date){
  const request=++technicianRequestNumber, box=$("#technicianOptions");box.innerHTML=`<div class="empty-state">${escapeHtml(translations[lang].technicianLoading)}</div>`;
  try{
    const result=await apiRequest(`/api/technicians?date=${encodeURIComponent(date)}`,{},false);if(request!==technicianRequestNumber)return;
    const list=Array.isArray(result.technicians)?result.technicians:[];
    if(!list.length){box.innerHTML=`<div class="empty-state">${escapeHtml(translations[lang].noTechnicians)}</div>`;return;}
    box.innerHTML=list.map((t,i)=>{const id=t.technician_id??t.id,name=t.name||"Technician",rating=Number(t.rating),distance=Number(t.distance),jobs=t.active_jobs??t.activeJobs??0;return `<label class="technician-option"><input type="radio" name="technician_id" value="${escapeHtml(id)}" ${i===0?"checked":""} required><span class="technician-avatar">${escapeHtml(name.charAt(0).toUpperCase())}</span><span class="technician-info"><strong>${escapeHtml(name)}</strong><small>${escapeHtml(translations[lang].rating)}: ${Number.isFinite(rating)?rating.toFixed(1):"—"} · ${escapeHtml(translations[lang].activeJobs)}: ${escapeHtml(jobs)} · ${escapeHtml(translations[lang].distance)}: ${Number.isFinite(distance)?distance.toFixed(1)+" km":"—"}</small></span><span class="technician-select">${i===0?"SELECTED":"SELECT"}</span></label>`;}).join("");
  }catch(error){if(request===technicianRequestNumber)box.innerHTML=`<div class="empty-state">${escapeHtml(error.message)}</div>`;}
}
async function startOnlinePayment(bookingId, method) {
  const result = await apiRequest("/api/payments/sslcommerz/initiate", {
    method: "POST",
    body: JSON.stringify({ booking_id: Number(bookingId), payment_method: method })
  });
  if (!result.gateway_url) throw new Error("SSLCommerz did not return a checkout URL.");
  window.location.assign(result.gateway_url);
}

$("#bookingForm").addEventListener("submit",async e=>{
  e.preventDefault();
  const tech=document.querySelector('input[name="technician_id"]:checked');
  const paymentChoice=document.querySelector('input[name="payment_method"]:checked');
  const date=$("#bookingDate").value,problem=$("#bookingProblem").value.trim(),address=$("#bookingAddress").value.trim();
  if(!date){showToast(translations[lang].noDate);return;}
  if(!problem||!address){showToast(translations[lang].requiredFields);return;}
  if(!tech){showToast(translations[lang].chooseTechnicianFirst);return;}
  if(!paymentChoice){showToast(lang==="en"?"Please choose a payment method.":"একটি পেমেন্ট পদ্ধতি নির্বাচন করুন।");return;}

  const button=$("#bookingSubmit");
  button.disabled=true;
  button.textContent=lang==="en"?"Please wait…":"অপেক্ষা করুন…";
  try{
    let bookingId=retryPaymentBookingId;
    if(!bookingId){
      const created=await apiRequest("/api/bookings",{
        method:"POST",
        body:JSON.stringify({service_id:Number($("#bookingServiceId").value),technician_id:Number(tech.value),problem,address,booking_date:date})
      });
      bookingId=Number(created.booking_id);
      retryPaymentBookingId=bookingId;
    }

    if(paymentChoice.value==="cash"){
      const cash=await apiRequest("/api/payments/cash",{
        method:"POST",
        body:JSON.stringify({booking_id:bookingId})
      });
      retryPaymentBookingId=null;
      closeBooking();
      $("#bookingForm").reset();
      showToast(`${translations[lang].cashBookingSaved} ${formatMoney(cash.amount)}`);
      $("#customerDashboard").hidden=false;
      await loadBookings();
      $("#customerDashboard").scrollIntoView({behavior:"smooth",block:"start"});
    }else{
      button.textContent=translations[lang].gatewayStarting;
      await startOnlinePayment(bookingId,paymentChoice.value);
    }
  }catch(error){
    console.error("Booking/payment request failed:", error);
    const message = error.message || translations[lang].bookingError;
    showToast(retryPaymentBookingId
      ? `${message} · Booking #${retryPaymentBookingId} is saved. Retry payment from My bookings.`
      : message);
    if (retryPaymentBookingId) {
      $("#customerDashboard").hidden = false;
      await loadBookings();
    }
  }finally{
    button.disabled=false;
    button.textContent=translations[lang].confirmBooking;
  }
});

// Customer tracking: GET /api/bookings is authenticated and returns this customer's bookings.
async function loadBookings(){
  if(!currentCustomer)return;const box=$("#bookingList");box.innerHTML=`<div class="empty-state">${escapeHtml(translations[lang].loadingBookings)}</div>`;
  try{
    const result=await apiRequest("/api/bookings"),list=Array.isArray(result.bookings)?result.bookings:[];
    if(!list.length){box.innerHTML=`<div class="empty-state">${escapeHtml(translations[lang].noBookings)}</div>`;return;}
    box.innerHTML=list.map(b=>{
      const id=b.booking_id??b.id,service=b.service_name||"Service",technician=b.technician_name||"Not assigned",status=b.status||"Pending",statusClass=status.toLowerCase().replace(/[^a-z0-9]+/g,"-"),phone=b.technician_phone||"",payment=b.payment_status||translations[lang].notPaid,paymentMethod=b.payment_method||"",paymentAmount=Number(b.payment_amount||0);
      const paymentState=String(payment).trim().toLowerCase();
      const canPay=['not paid','not_paid','failed','cancelled',''].includes(paymentState)&&String(status).toLowerCase()!=='cancelled';
      const paymentActions=canPay?`<div class="booking-payment-actions"><span class="payment-retry-hint">${paymentState==='failed'||paymentState==='cancelled'?'Payment did not complete. Retry securely:':'Choose an online payment method:'}</span><button type="button" class="payment-retry-btn" data-pay-booking="${escapeHtml(id)}" data-pay-method="bkash">${escapeHtml(translations[lang].payWithBkash)}</button><button type="button" class="payment-retry-btn" data-pay-booking="${escapeHtml(id)}" data-pay-method="nagad">${escapeHtml(translations[lang].payWithNagad)}</button></div>`:"";
      const paymentLabel=`${paymentMethod?paymentMethod+" · ":""}${payment}${paymentAmount>0?" · "+formatMoney(paymentAmount):""}`;
      return `<article class="booking-card"><div class="booking-card-top"><div><span class="result-kicker">${escapeHtml(translations[lang].bookingId)} #${escapeHtml(id)}</span><h3>${escapeHtml(service)}</h3></div><span class="booking-status status-${escapeHtml(statusClass)}">${escapeHtml(status)}</span></div><div class="booking-details"><span><small>${escapeHtml(translations[lang].technician)}</small><strong>${escapeHtml(technician)}</strong></span><span><small>${escapeHtml(translations[lang].date)}</small><strong>${formatDate(b.booking_date)}</strong></span><span><small>${escapeHtml(translations[lang].payment)}</small><strong>${escapeHtml(paymentLabel)}</strong></span></div><p class="booking-problem"><strong>${escapeHtml(translations[lang].problem)}:</strong> ${escapeHtml(b.problem||"—")}</p><p class="booking-problem"><strong>${escapeHtml(translations[lang].address)}:</strong> ${escapeHtml(b.address||"—")}</p>${phone?`<a class="call-technician" href="tel:${escapeHtml(phone)}">${escapeHtml(translations[lang].callTechnician)} · ${escapeHtml(phone)}</a>`:""}${paymentActions}</article>`;
    }).join("");
    box.querySelectorAll('[data-pay-booking]').forEach(button=>button.addEventListener('click',async()=>{
      const bookingId=Number(button.dataset.payBooking),method=button.dataset.payMethod;
      button.disabled=true;
      try{await startOnlinePayment(bookingId,method);}
      catch(error){showToast(error.message||translations[lang].paymentFailed);button.disabled=false;}
    }));
  }catch(error){box.innerHTML=`<div class="empty-state">${escapeHtml(error.message)}</div>`;if(/401|unauthori[sz]ed|session/i.test(error.message)){sessionStorage.removeItem(TOKEN_KEY);currentCustomer=null;updateAccountUI();showToast(translations[lang].sessionExpired);}}
}

$("#proLearn").addEventListener("click",()=>{window.location.href="technician.html";});
$("#menuToggle").addEventListener("click",()=>$(".desktop-nav").classList.toggle("mobile-nav-open"));
document.querySelectorAll(".desktop-nav a").forEach(a=>a.addEventListener("click",()=>$(".desktop-nav").classList.remove("mobile-nav-open")));

function showPaymentReturnMessage(){
  const params=new URLSearchParams(window.location.search);
  const result=params.get("payment");
  if(!result)return;
  const messages={success:translations[lang].paymentSuccess,review:translations[lang].paymentReview,failed:translations[lang].paymentFailed,cancelled:translations[lang].paymentCancelled,verification_pending:translations[lang].paymentPending};
  showToast(messages[result]||translations[lang].paymentPending);
  if(result){history.replaceState({},document.title,window.location.pathname+window.location.hash);}
}

applyLanguage();
showPaymentReturnMessage();
loadServices();
restoreSession();
