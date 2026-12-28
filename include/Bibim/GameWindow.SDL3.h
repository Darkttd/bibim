#pragma once
#ifndef __BIBIM_GAMEWINDOW_SDL3_H__
#define __BIBIM_GAMEWINDOW_SDL3_H__

#include <Bibim/FWD.h>
#if (defined(BIBIM_USE_SDL3))

#include <Bibim/Window.h>
#include <Bibim/String.h>
#include <vector>

namespace Bibim
{
    class GameWindow : public Window
    {
        BBModuleClass(GameWindow, Window, 'G', 'W', 'I', 'N');
        public:
            class DropFileEventListener
            {
                public:
                    virtual ~DropFileEventListener() { }

                    virtual void OnWindowFileDropped(Window* window, const char* filename) = 0;
            };

        public:
            GameWindow();

            void MoveToScreenCenter();

            virtual void Close();

            const String& GetTitle() const;
            void SetTitle(const String& value);

            virtual Point2 GetPosition() const;
            virtual void   SetPosition(Point2 value);

            // GetSize is in pixels, like mouse positions. SetSize takes window units,
            // which are CSS pixels on the web and the same as pixels elsewhere.
            virtual Point2 GetSize() const;
            virtual void   SetSize(Point2 value);

            float GetPixelDensity() const;

            virtual bool GetVisible() const;
            virtual void SetVisible(bool value);

            bool GetFullscreenStyle() const;
            void SetFullscreenStyle(bool value);

            virtual bool IsForeground() const;

            // The SDL_Window*.
            virtual void* GetHandle() const;
            virtual void* GetDisplayHandle() const;

            void AddDropFileEventListener(DropFileEventListener* listener);
            void RemoveDropFileEventListener(DropFileEventListener* listener);

        public:
            void RaiseDropFileEvent(const char* filename);
            void UpdateSize();

        protected:
            virtual ~GameWindow();

        protected:
            virtual void OnCreated();
            virtual void OnDestroy();
            virtual void OnSnapShot();
            virtual bool OnCommand(int commandID, int controlID, void* handle);
            virtual bool OnPaint();

        private:
            bool EnsureHandle();
            void CreateHandle();

        private:
            void* handle;
            String title;
            Point2 position;
            Point2 size;
            bool visible;
            bool closed;

            std::vector<DropFileEventListener*> dropFileEventListeners;
    };
}

#endif
#endif
