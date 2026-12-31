# Google accounts in BloodTube

Public browsing and playback work without an account. Signing in identifies your Google account by its verified email. **Connecting YouTube is optional** and requires additional consent. It lets you choose a subscribed channel and browse its public videos. It does not unlock private videos, import browser cookies, or sync My List or History.

## One-time setup for a local build

1. Choose your own project in [Google Cloud](https://console.cloud.google.com/auth/clients). Configure Google Auth Platform branding and audience. If the project is in testing, add the Google account you will use as a test user.
2. Create an OAuth client of type **Desktop app** and download the JSON. Keep it private. Do not commit it, paste it in chat or add it to the app bundle. BloodTube expects the downloaded file's `installed` configuration.
3. For subscriptions, also enable [YouTube Data API v3](https://console.cloud.google.com/apis/library/youtube.googleapis.com) in that project and configure the read-only YouTube scope under Data Access.
4. Launch the executable with `-EnableGoogleSignIn YES` and open **Account → Choose JSON…** in BloodTube. Select the JSON, choose **Sign in with Google** and confirm your account in your default browser. BloodTube waits up to three minutes. When the browser says to return, check the account sheet in BloodTube.
5. To see subscriptions, choose **Connect YouTube…** and consent using the same account. Choose a channel and click **Browse**. Use **Next 50** for additional pages. Later, choose **Account → Subscriptions**.

Only one account is connected at a time. Use **Sign Out** to clear BloodTube’s account and refresh token from the Mac. This leaves the desktop client configuration available for the next sign-in. To remove that too, open Account again and select **Forget Client**. Local sign-out does not sign you out of the browser, remove your local watch history or revoke Google’s grant. Manage grants in [Google Account connections](https://myaccount.google.com/connections).

## How it works

- [Google's desktop OAuth flow](https://developers.google.com/identity/protocols/oauth2/native-app) uses the system browser, a random loopback port on 127.0.0.1, a random state value and PKCE S256. The callback listener closes on success, cancellation or timeout. Passwords stay with Google.
- Initial scopes are `openid email`. BloodTube requests the verified email and persistent account ID from [Google UserInfo](https://developers.google.com/identity/openid-connect/openid-connect). The displayed email is the last verified identity. The next subscription request refreshes and verifies it again.
- The optional second grant includes `https://www.googleapis.com/auth/youtube.readonly`. Google’s scope covers the YouTube account more broadly than the feature uses. BloodTube calls [subscriptions.list](https://developers.google.com/youtube/data/reference/rest/v3/subscriptions/list) with `mine=true`. Only the public channel ID and name are passed to the browsing interface. The video helper does not receive OAuth credentials.
- The OAuth configuration, identity and refresh token are stored in a local macOS Keychain entry under `local.bloodtube.videos.classic.Google`. Access tokens stay in memory for the request. An ad-hoc signed rebuild can prompt for Keychain access again. If a grant expires or is revoked, sign out locally and authorize again.
- This is a local developer setup. Public distribution needs a configured project, an appropriate OAuth consent screen, applicable Google verification and release signing. Review [Google’s OAuth guidance](https://developers.google.com/identity/protocols/oauth2/resources/best-practices) before distribution.
