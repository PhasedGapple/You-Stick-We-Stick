## You Stick We Stick
Design Stickers, Get Stickers, Repeat.
## Demo
The demo is avaiable at: \
https://stickers.faked.my.id/
## What's misssing?
- I did not include a reviewer tool due to there being no way to even estimate how it will be.
- I did not include anything for fullfilling stickers, because we are not sure how that process would work.
## Compiling
First, install vcpkg with the configuration for your compiler and run the following command to install the packages.
```vcpkg install cpp-httplib[openssl] nlohmann-json libsodium sqlite3```
Then, compile the vcxproj project with your preferred compiler.
## Config
To run this, you have to make a file called **config.json** if you are compiling yourself. \
```
{
  "client-id": "YOUR-AUTH-ID",
  "client-secret": "I wont tell you",
  "redirect_uri": "http://localhost:7050/auth/oauth/callback -- change to your running url",
  "port": 7050
}
```
\
Client ID and secret are from auth.hackclub.com you can make an application by enabling developer mode. Redirect URI is a full link of where you will be sent after login, it must match the one set in HackClub Auth. Port is the port to run the site on.
## What can you currently do?
- You can submit projects, they just wont get reviewed.
- You can check out the faq on the index page. - You can see your most 3 recent projects on the dashboard home.
- You can see a concept of how it is supposed to look with this YSWS, this is the **main purpose** of this draft.
## Pictures
**Index Page**: \
<img width="1919" height="955" alt="image" src="https://github.com/user-attachments/assets/337c18be-0e26-45d7-90af-f5e3b5457b08" /> \
**Dashboard**: \
<img width="1917" height="1004" alt="image" src="https://github.com/user-attachments/assets/f6f31c33-18a2-4093-b1c2-a7a643838a1e" /> \
**Projects Page**: \
<img width="1919" height="952" alt="image" src="https://github.com/user-attachments/assets/83fb24d6-e89f-4f61-af02-d31ea4df7b14" /> \
**Shop**: \
<img width="1919" height="949" alt="image" src="https://github.com/user-attachments/assets/f3d9c230-1177-465f-9383-b078e383fb78" />
## Assets
All required files for the app are in the static folder. Make sure the static folder also exists in the compiled application folder.
## Usage of AI
I used AI for some of the functions and recommendations for CSS and Javascript and DB recommendations.
