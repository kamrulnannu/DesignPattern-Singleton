#include <bits/stdc++.h>

using namespace std;

template <class T>
class ArrayOfObject_v1
{
    private:
        ArrayOfObject_v1(int sz)
        {
            m_Array.resize(sz);
        }
        vector<T> m_Array;

        // std::shared_mutex m_ShrMutex;
        /*
         * The above commented line will cause compile error. Because const function like
         * get() below try to modify mutex status which is not allowed. So we
         * need to use mutable as shown below line.
         */
        mutable std::shared_mutex m_ShrMutex;

    public:
        static ArrayOfObject_v1 & Instance(int sz = 10)
        {
            static ArrayOfObject_v1 ao (sz);

            return ao;
        }

        T set(int idx, T obj)
        {
            // Write exclusive, only one thread can access
            std::lock_guard<std::shared_mutex> lck(m_ShrMutex);

            if (idx < 0 || idx >= m_Array.size())
                throw std::out_of_range("set: Index out of range");

            T  ret = m_Array[idx];
            m_Array[idx] = obj;

            return ret;  // Return old value
        }

        T get (int idx) const
        {
            // Multiple reader can access the m_Array
            std::shared_lock<std::shared_mutex> lck(m_ShrMutex);

            if (idx < 0 || idx >= m_Array.size())
                throw std::out_of_range("set: Index out of range");
            
            return m_Array[idx];
        }

        void resize(int sz)
        {
            // Write exclusive, only one thread can access
            std::lock_guard<std::shared_mutex> lck(m_ShrMutex);

            m_Array.resize(sz);
        }

        void show() const
        {
            // One thread can access the m_Array
            std::lock_guard<std::shared_mutex> lck(m_ShrMutex);

            cout<<"Data in array:\n";
            for_each(m_Array.begin(), m_Array.end(), 
                    [] (T d) { cout<<" "<<d; });
            cout<<endl;
        }

        int size() const
        {
            // Multiple reader can access the m_Array
            std::shared_lock<std::shared_mutex> lck(m_ShrMutex);

            return m_Array.size();
        }
};

/*
 * The following v2 version of signlton will allocate from heap.
 * The above v1 version will allocate from call stack.
 */
template <class T>
class ArrayOfObject_v2
{
    private:
        ArrayOfObject_v2(int sz)
        {
            m_Array = std::make_unique<vector<T>>();
            m_Array->resize(sz);
        }
        std::unique_ptr<vector<T>> m_Array = nullptr; 

        // std::shared_mutex m_ShrMutex;
        /*
         * The above commented line will cause compile error. Because const function like
         * get() below try to modify mutex status which is not allowed. So we
         * need to use mutable as show below line.
         */
        mutable std::shared_mutex m_ShrMutex;

    public:
        static ArrayOfObject_v2 & Instance(int sz = 10)
        {
            static ArrayOfObject_v2 ao (sz);

            return ao;
        }

        T set(int idx, T obj)
        {
            // Write exclusive, only one thread can access
            std::lock_guard<std::shared_mutex> lck(m_ShrMutex);

            if (idx < 0 || idx >= m_Array->size())
                throw std::out_of_range("set: Index out of range");

            T  ret = m_Array->at(idx); // We can't use m_Array[] here
            m_Array->at(idx) = obj;

            return ret;  // Return old value
        }

        T get (int idx) const
        {
            // Multiple reader can access the m_Array
            std::shared_lock<std::shared_mutex> lck(m_ShrMutex);

            if (idx < 0 || idx >= m_Array->size())
                throw std::out_of_range("set: Index out of range");
            
            return m_Array->at(idx);
        }

        void resize(int sz)
        {
            // Write exclusive, only pne thread can access
            std::lock_guard<std::shared_mutex> lck(m_ShrMutex);

            m_Array->resize(sz);
        }

        void show() const
        {
            // Multiple reader can access the m_Array
            std::lock_guard<std::shared_mutex> lck(m_ShrMutex);

            cout<<"Data in array:\n";
            for_each(m_Array->begin(), m_Array->end(), 
                    [] (T d) { cout<<" "<<d; });
            cout<<endl;
        }

        int size() const
        {
            // Multiple reader can access the m_Array
            std::shared_lock<std::shared_mutex> lck(m_ShrMutex);

            return m_Array->size();
        }
};

//void ThreadFunc(ArrayOfObject_v1<int> & singleton_, int command_, int tid)
void ThreadFunc(ArrayOfObject_v2<int> & singleton_, int command_, int tid)
{
    static std::mutex g_Mtx;
    g_Mtx.lock();
    cout<<"Begin: tid = "<< tid<<", Cmd="<<command_<<endl;
    g_Mtx.unlock();

    auto idx = [](int sz)
    {
        return (rand() % sz);
    };

    try
    {
        switch(command_)
        {
            case 1: // Set
            {
                for (int j = 0; j < 10; ++j)
                {
                    int x = rand() % 500;
                    int i = idx(singleton_.size());
                    singleton_.set(i, x);
                    g_Mtx.lock();
                    cout<<"set: tid = " << tid << ", idx=" << i <<", data="<< x << endl;
                    g_Mtx.unlock();
                }
                break;
            }
            case 2: // get
            {
                for(int j = 0; (j < 5); ++j)
                {
                    int i = idx(singleton_.size());
                    int y = singleton_.get(i);
                    g_Mtx.lock();
                    cout<<"get: tid = " << tid << ", idx=" << i <<", data="<< y << endl;
                    g_Mtx.unlock();
                }
                break;
            }
            case 3: // resize
            {
                int sz = rand() % 200;
                singleton_.resize(sz);
                g_Mtx.lock();
                cout<<"resize: tid = "<< tid<<", sz="<<sz<<endl;
                g_Mtx.unlock();
                break;
            }
            default:  // show
            {
                g_Mtx.lock();
                singleton_.show();
                g_Mtx.unlock();
                break;
            }
        }
    }
    catch(std::exception & e)
    {
        cout<<e.what()<<endl;
    }
    g_Mtx.lock();
    cout<<"End: tid = "<< tid<<", Cmd="<<command_<<endl;
    g_Mtx.unlock();
}

int main()
{
    int sz = 20;

    //ArrayOfObject_v1<int> & singleton = ArrayOfObject_v1<int>::Instance(sz);
    ArrayOfObject_v2<int> & singleton = ArrayOfObject_v2<int>::Instance(sz);
    
    std::srand(unsigned (std::time(0)));

    jthread jt1(ThreadFunc, std::ref(singleton), 1, 1);
    jthread jt2(ThreadFunc, std::ref(singleton), 2, 2);
    jthread jt3(ThreadFunc, std::ref(singleton), 1, 3);
    jthread jt4(ThreadFunc, std::ref(singleton), 3, 4);
    jthread jt5(ThreadFunc, std::ref(singleton), 4, 5);
    jthread jt6(ThreadFunc, std::ref(singleton), 2, 6);
    jthread jt7(ThreadFunc, std::ref(singleton), 2, 7);
    jthread jt8(ThreadFunc, std::ref(singleton), 3, 8);
    
    /* 
     * Here note that we don't have to call join when we use jthread which is
     * automatically joinable. The main thread will not wait for above threads
     * unless we explicitly call jthread:join() or sleep. jthread is introduced
     * in C++20. jthread is also interuptable via std::interrupt_token
     *
     * But if we use std::thread and don't call join(), the programm will
     * abort and core dump.
     */
    // std::this_thread::sleep_for(1s);
    cout<<"Done\n";

    singleton.show();
}

