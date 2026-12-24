#pragma once
#include "rpc_router.h"
#include "rpc_server_info.h"
#include "rpc_worker.h"
#include <condition_variable>
#include <forward_list>
#include <thread>

namespace tongos
{
	class TONGOSGRPC_API RpcServer
	{
	public:
		RpcServer(std::string address, RpcRouter& router,
		          std::chrono::milliseconds shutdown_timeout_ms =
			          std::chrono::milliseconds(1000));
		~RpcServer();

		void addWorker(RpcWorker::Callback callback);
		bool start();
		void wait();

	private:
		grpc::ServerBuilder server_builder;
		std::string address;
		RpcServerInfo rpc_server_info;
		std::chrono::milliseconds shutdown_timeout_ms;

		std::unique_ptr<grpc::Server> server;
		std::forward_list<RpcWorker> rpc_workers;
		int index;
	};
} // namespace tongos
