# Fixora API Contract — Proposed

These are the target routes for the next Drogon implementation phase. They are a contract, not a claim that the routes already exist.

| Method | Route | Role | Purpose |
|---|---|---|---|
| POST | `/api/auth/register` | Public | Create customer account |
| POST | `/api/auth/login` | Public | Authenticate and create session |
| POST | `/api/auth/logout` | Authenticated | Revoke current session |
| GET | `/api/auth/me` | Authenticated | Current user/profile |
| GET | `/api/services` | Public | List/search/filter active services |
| GET | `/api/technicians` | Public/Auth | List technicians with service/date/area filters |
| POST | `/api/service-requests` | Customer | Create request without forcing a technician |
| GET | `/api/service-requests/mine` | Customer | Customer's requests |
| POST | `/api/service-requests/{id}/quotations` | Provider | Submit quotation |
| GET | `/api/service-requests/{id}/quotations` | Customer | Compare quotations |
| POST | `/api/quotations/{id}/accept` | Customer | Accept quotation and confirm booking |
| POST | `/api/bookings` | Customer | Create booking (existing route; preserve and evolve carefully) |
| GET | `/api/bookings/mine` | Customer | List own bookings |
| GET | `/api/bookings/{id}` | Owner/Admin | Booking detail |
| GET | `/api/bookings/{id}/tracking` | Owner/Assigned Provider/Admin | Timestamped status history |
| POST | `/api/bookings/{id}/tracking` | Assigned Provider/Admin | Append progress event |
| POST | `/api/bookings/{id}/payment-intent` | Customer | Start payment |
| POST | `/api/payments/webhook/{gateway}` | Gateway | Verified server callback |
| GET | `/api/bookings/{id}/payments` | Owner/Admin | Payment history |
| POST | `/api/bookings/{id}/reviews` | Customer | Review completed booking |

## Example payloads

### Register
```json
{"name":"Habiba Rahman","email":"customer@example.com","phone":"01700000000","password":"use-a-strong-password","address":"Dhaka, Bangladesh"}
```

### Create service request
```json
{"service_id":2,"problem":"Electrical repair required","address":"Dhaka, Bangladesh","preferred_date":"2026-12-12"}
```

### Provider quotation
```json
{"amount":2000.00,"currency":"BDT","work_scope":"Inspection and electrical repair","estimated_duration_minutes":120,"valid_until":"2026-12-09T18:00:00+06:00"}
```

### Tracking event
```json
{"status":"Technician Arrived","note":"Technician has reached the service address."}
```

## Important validation
- Customer ID must come from the authenticated session, not a client-supplied `customer_id`.
- A customer can only view or mutate their own requests, bookings and payment records.
- A provider can only quote requests in their approved service area/category and within availability.
- Do not allow duplicate provider assignment for conflicting active jobs.
- Preferred date must be today or a future date in the business timezone.
- Keep a history row for each status change; do not overwrite the only evidence of previous progress.
- Payment status changes only after verified gateway callback or trusted server-side reconciliation.
