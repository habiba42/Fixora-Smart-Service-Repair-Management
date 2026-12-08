# Qt 6 / QML Android client plan

Build this client in parallel with the web frontend. Reuse the API contract in `../docs/API_CONTRACT.md`.

Suggested structure:
```
mobile_qt/
  CMakeLists.txt
  main.cpp
  qml/
    Main.qml
    pages/
      WelcomePage.qml
      LoginPage.qml
      SignupPage.qml
      HomePage.qml
      ServiceSearchPage.qml
      RequestServicePage.qml
      QuotationsPage.qml
      BookingDetailsPage.qml
      TrackingPage.qml
      PaymentPage.qml
      ProfilePage.qml
    components/
      FixoraButton.qml
      ServiceTile.qml
      StatusTimeline.qml
  src/
    ApiClient.h / ApiClient.cpp
    SessionStore.h / SessionStore.cpp
    TranslationModel.h / TranslationModel.cpp
```
- Use Qt Network (`QNetworkAccessManager`) for Drogon JSON APIs.
- Use Qt Linguist or a simple translation model for English/Bangla.
- Keep API base URL configurable: emulator uses the host machine's reachable LAN address, not `localhost`; physical Android devices use the development machine's LAN IP.
- Store session credentials using Android secure storage; never hardcode secrets.
- Screens: signup/login, service search, request, quotation comparison, booking detail, tracking timeline, payment status and profile.
